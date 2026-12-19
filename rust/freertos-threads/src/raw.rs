//! A fronteira com o C: as funções do `pthread` e da picolibc, e os tipos que
//! precisam de `unsafe`. Os leiautes repetem os de `pthread.h`, e o
//! `port/pthread/sync.c` confere os tamanhos.

use alloc::boxed::Box;
use core::alloc::{GlobalAlloc, Layout};
use core::cell::UnsafeCell;
use core::ffi::{CStr, c_char, c_int, c_void};
use core::marker::PhantomData;
use core::ops::{Deref, DerefMut};
use core::ptr::{null, null_mut};
use core::time::Duration;

#[repr(C)]
struct RawMutex {
    handle: *mut c_void,
    kind: c_int,
}

#[repr(C)]
struct RawCond {
    head: *mut c_void,
}

#[repr(C)]
struct Timespec {
    seconds: i64,
    nanos: i32,
}

type Start = extern "C" fn(*mut c_void) -> *mut c_void;

unsafe extern "C" {
    fn pthread_create(
        thread: *mut *mut c_void,
        attr: *const c_void,
        start: Start,
        argument: *mut c_void,
    ) -> c_int;
    fn pthread_join(thread: *mut c_void, result: *mut *mut c_void) -> c_int;
    fn pthread_detach(thread: *mut c_void) -> c_int;
    fn pthread_mutex_lock(mutex: *mut RawMutex) -> c_int;
    fn pthread_mutex_unlock(mutex: *mut RawMutex) -> c_int;
    fn pthread_cond_wait(cond: *mut RawCond, mutex: *mut RawMutex) -> c_int;
    fn pthread_cond_signal(cond: *mut RawCond) -> c_int;
    fn pthread_cond_broadcast(cond: *mut RawCond) -> c_int;
    fn sched_yield() -> c_int;
    fn nanosleep(duration: *const Timespec, remaining: *mut Timespec) -> c_int;
    fn memalign(alignment: usize, size: usize) -> *mut u8;
    fn free(pointer: *mut u8);
    fn puts(text: *const c_char) -> c_int;
    #[link_name = "abort"]
    fn c_abort() -> !;
}

struct Picolibc;

// SAFETY: `memalign` devolve um bloco do tamanho e alinhamento pedidos ou nulo,
// e as travas da picolibc (port/libs/locks.c) protegem o heap entre tarefas.
unsafe impl GlobalAlloc for Picolibc {
    unsafe fn alloc(&self, layout: Layout) -> *mut u8 {
        // SAFETY: o alinhamento de um `Layout` é uma potência de dois.
        unsafe { memalign(layout.align(), layout.size()) }
    }

    unsafe fn dealloc(&self, pointer: *mut u8, _layout: Layout) {
        // SAFETY: o chamador entrega um bloco que veio de `alloc`.
        unsafe { free(pointer) }
    }
}

#[global_allocator]
static HEAP: Picolibc = Picolibc;

/// O número de erro devolvido pelo `pthread`.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Error(pub c_int);

/// Uma thread criada por [`spawn`], que devolve um `T`.
///
/// Descartar sem [`JoinHandle::join`] solta a thread; um resultado que ocupa
/// memória não é liberado.
pub struct JoinHandle<T> {
    thread: *mut c_void,
    result: PhantomData<T>,
}

extern "C" fn run<F: FnOnce() -> T, T>(argument: *mut c_void) -> *mut c_void {
    // SAFETY: `spawn` passa o `Box<F>` que ele soltou, a uma só thread.
    let body = unsafe { Box::from_raw(argument.cast::<F>()) };
    Box::into_raw(Box::new(body())).cast()
}

/// Cria uma thread que roda `body`.
///
/// # Errors
///
/// Devolve o erro do `pthread_create` quando falta memória para a thread.
pub fn spawn<F, T>(body: F) -> Result<JoinHandle<T>, Error>
where
    F: FnOnce() -> T + Send + 'static,
    T: Send + 'static,
{
    let argument = Box::into_raw(Box::new(body)).cast::<c_void>();
    let mut thread = null_mut();
    // SAFETY: `run::<F, T>` recebe o tipo que foi posto em `argument`.
    let status = unsafe { pthread_create(&mut thread, null(), run::<F, T>, argument) };
    if status != 0 {
        // SAFETY: a thread não foi criada, e o `Box` continua daqui.
        drop(unsafe { Box::from_raw(argument.cast::<F>()) });
        return Err(Error(status));
    }
    Ok(JoinHandle {
        thread,
        result: PhantomData,
    })
}

impl<T> JoinHandle<T> {
    /// Espera a thread terminar e devolve o resultado dela.
    ///
    /// # Errors
    ///
    /// Devolve o erro do `pthread_join`, como quando a thread junta a si mesma.
    pub fn join(self) -> Result<T, Error> {
        let mut result = null_mut();
        // SAFETY: a thread é juntável, porque `join` consome o único dono.
        let status = unsafe { pthread_join(self.thread, &mut result) };
        core::mem::forget(self);
        if status != 0 {
            return Err(Error(status));
        }
        // SAFETY: `run` devolveu um `Box<T>` por `Box::into_raw`.
        Ok(*unsafe { Box::from_raw(result.cast::<T>()) })
    }
}

impl<T> Drop for JoinHandle<T> {
    fn drop(&mut self) {
        // SAFETY: a thread não foi juntada nem solta.
        unsafe { pthread_detach(self.thread) };
    }
}

/// Trava com o dado que ela protege; serve para um `static`.
pub struct Mutex<T> {
    raw: UnsafeCell<RawMutex>,
    data: UnsafeCell<T>,
}

// SAFETY: o dado só é alcançado por quem segura a trava.
unsafe impl<T: Send> Send for Mutex<T> {}
// SAFETY: idem.
unsafe impl<T: Send> Sync for Mutex<T> {}

impl<T> Mutex<T> {
    /// Cria uma trava solta.
    pub const fn new(data: T) -> Self {
        Self {
            raw: UnsafeCell::new(RawMutex {
                handle: null_mut(),
                kind: 0,
            }),
            data: UnsafeCell::new(data),
        }
    }

    /// Segura a trava até o fim da vida do valor devolvido.
    pub fn lock(&self) -> MutexGuard<'_, T> {
        // SAFETY: o ponteiro vale enquanto a trava existe, e o C o sincroniza.
        unsafe { pthread_mutex_lock(self.raw.get()) };
        MutexGuard {
            mutex: self,
            not_send: PhantomData,
        }
    }
}

/// A trava segura; solta ao sair de escopo, na mesma thread.
pub struct MutexGuard<'a, T> {
    mutex: &'a Mutex<T>,
    not_send: PhantomData<*const ()>,
}

impl<T> Deref for MutexGuard<'_, T> {
    type Target = T;

    fn deref(&self) -> &T {
        // SAFETY: a trava está segura por este valor.
        unsafe { &*self.mutex.data.get() }
    }
}

impl<T> DerefMut for MutexGuard<'_, T> {
    fn deref_mut(&mut self) -> &mut T {
        // SAFETY: a trava está segura, e o empréstimo de `self` é exclusivo.
        unsafe { &mut *self.mutex.data.get() }
    }
}

impl<T> Drop for MutexGuard<'_, T> {
    fn drop(&mut self) {
        // SAFETY: esta thread segura a trava.
        unsafe { pthread_mutex_unlock(self.mutex.raw.get()) };
    }
}

/// Variável de condição; serve para um `static`.
pub struct Condvar {
    raw: UnsafeCell<RawCond>,
}

// SAFETY: o C protege a fila de espera com o escalonador suspenso.
unsafe impl Sync for Condvar {}
// SAFETY: idem.
unsafe impl Send for Condvar {}

impl Condvar {
    /// Cria uma variável sem ninguém esperando.
    #[must_use]
    pub const fn new() -> Self {
        Self {
            raw: UnsafeCell::new(RawCond { head: null_mut() }),
        }
    }

    /// Solta a trava, espera um aviso e a segura de novo.
    pub fn wait<'a, T>(&self, guard: MutexGuard<'a, T>) -> MutexGuard<'a, T> {
        // SAFETY: a thread segura a trava de `guard`.
        unsafe { pthread_cond_wait(self.raw.get(), guard.mutex.raw.get()) };
        guard
    }

    /// Acorda a thread que espera há mais tempo.
    pub fn notify_one(&self) {
        // SAFETY: o ponteiro vale enquanto a variável existe.
        unsafe { pthread_cond_signal(self.raw.get()) };
    }

    /// Acorda todas as threads que esperam.
    pub fn notify_all(&self) {
        // SAFETY: idem.
        unsafe { pthread_cond_broadcast(self.raw.get()) };
    }
}

impl Default for Condvar {
    fn default() -> Self {
        Self::new()
    }
}

/// Cede o processador a outra thread pronta.
pub fn yield_now() {
    // SAFETY: a função não tem pré-condições.
    unsafe { sched_yield() };
}

/// Dorme ao menos `duration`, na resolução do tick.
pub fn sleep(duration: Duration) {
    let request = Timespec {
        seconds: i64::try_from(duration.as_secs()).unwrap_or(i64::MAX),
        nanos: duration.subsec_nanos().cast_signed(),
    };
    // SAFETY: o ponteiro vale durante a chamada, e o resto não é pedido.
    unsafe { nanosleep(&request, null_mut()) };
}

/// Escreve uma linha na saída padrão da picolibc.
pub fn print(line: &CStr) {
    // SAFETY: um `CStr` termina em zero.
    unsafe { puts(line.as_ptr()) };
}

/// Encerra o programa com falha, como o `abort` do C.
pub fn abort() -> ! {
    // SAFETY: a função não tem pré-condições.
    unsafe { c_abort() }
}
