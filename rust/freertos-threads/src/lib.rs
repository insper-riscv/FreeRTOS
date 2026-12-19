//! Threads, travas e variáveis de condição sobre o `pthread` deste porte, para
//! um programa `no_std` num hart sem a extensão A, em que `alloc::sync` não
//! existe.
//!
//! O programa é uma biblioteca estática ligada pelo GCC com o FreeRTOS e o
//! `port/pthread`. O estado compartilhado fica em `static`, protegido por
//! [`Mutex`]. O alocador global é o `malloc` da picolibc.

#![no_std]

extern crate alloc;

mod once;
mod raw;

pub use once::Once;
pub use raw::{
    Condvar, Error, JoinHandle, Mutex, MutexGuard, abort, print, sleep, spawn, yield_now,
};
