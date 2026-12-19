//! O programa, sem `unsafe`.

#![forbid(unsafe_code)]

use core::ffi::c_int;
use core::time::Duration;

use freertos_threads::{Condvar, Mutex, Once, print, sleep, spawn, yield_now};

const THREADS: u32 = 3;
const ROUNDS: u32 = 200;

static TOTAL: Mutex<u32> = Mutex::new(0);
static READY: Mutex<u32> = Mutex::new(0);
static READY_CHANGED: Condvar = Condvar::new();
static ONCE: Once = Once::new();
static INITIALIZATIONS: Mutex<u32> = Mutex::new(0);

fn work(id: u32) -> u32 {
    ONCE.call_once(|| {
        sleep(Duration::from_millis(2));
        *INITIALIZATIONS.lock() += 1;
    });
    for round in 0..ROUNDS {
        let mut total = TOTAL.lock();
        let seen = *total;
        if round % 8 == 0 {
            yield_now();
        }
        *total = seen + 1;
    }
    *READY.lock() += 1;
    READY_CHANGED.notify_all();
    id * 10
}

/// Roda as threads e confere os resultados.
pub(crate) fn run() -> c_int {
    let mut failures = 0;
    let handles: [_; THREADS as usize] = core::array::from_fn(|index| {
        let id = u32::try_from(index).unwrap_or_default() + 1;
        spawn(move || work(id))
    });
    let mut ready = READY.lock();
    while handles.iter().all(Result::is_ok) && *ready < THREADS {
        ready = READY_CHANGED.wait(ready);
    }
    drop(ready);
    let mut results = 0;
    for handle in handles {
        match handle.and_then(|thread| thread.join()) {
            Ok(result) => results += result,
            Err(_) => failures += 1,
        }
    }
    failures += c_int::from(results != 60);
    failures += c_int::from(*TOTAL.lock() != THREADS * ROUNDS);
    failures += c_int::from(*INITIALIZATIONS.lock() != 1);
    print(if failures == 0 {
        c"rust threads: 0 failures"
    } else {
        c"rust threads: FAIL"
    });
    failures
}
