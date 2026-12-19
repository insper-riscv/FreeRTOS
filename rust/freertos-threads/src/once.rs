//! Inicialização única, sobre a trava.

#![forbid(unsafe_code)]

use crate::raw::Mutex;

/// Roda uma inicialização uma única vez entre as threads.
pub struct Once {
    done: Mutex<bool>,
}

impl Once {
    /// Cria um `Once` que ainda não rodou.
    #[must_use]
    pub const fn new() -> Self {
        Self {
            done: Mutex::new(false),
        }
    }

    /// Roda `init` se nenhuma thread o fez; quem chega durante a execução
    /// espera ela terminar.
    pub fn call_once(&self, init: impl FnOnce()) {
        let mut done = self.done.lock();
        if !*done {
            init();
            *done = true;
        }
    }
}

impl Default for Once {
    fn default() -> Self {
        Self::new()
    }
}
