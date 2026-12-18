# Several tasks and the C and C++ libraries

🌐 [Português](../pt-br/libs.md) · [English](libs.md)

The C (picolibc) and C++ (`libstdc++`) libraries of the organization are generated on demand by the `libs-build` command, of the `ci-elf` image, for the architecture of the processor. GCC is built without thread support, so a program with several tasks needs the files of `port/libs`.

## 1. Parts

The objects are linked straight into the program, so that they replace the definitions of the libraries.

| File | Shared state it protects | Symptom without it |
| :--- | :--- | :--- |
| `port/libs/locks.c` | `malloc`, `atexit`, environment and time zone, with the locks of the picolibc | Misaligned access inside `malloc` |
| `port/libs/atomics.c` | 4-byte atomic operations on a hart without the A extension | Link error on `__atomic_*` |
| `port/libs/cxx_eh_globals.cpp` | Stack of exceptions in flight, one per task | A task rethrows the exception of another one |
| `port/libs/cxx_guard.cpp` | Construction of a local `static` variable | `__gnu_cxx::recursive_init_error` in the second task |
| `port/libs/cxx_unwind.cpp` | Table used to unwind the stack, prepared before the scheduler | Abort on the first exception thrown by two tasks |

The locks suspend the scheduler, so an interrupt routine cannot call `malloc`.

## 2. Reference counting

The reference count of `std::shared_ptr` is decided by the `libstdc++` headers and is not atomic in the library without threads. A `shared_ptr` used by more than one task requires the `libstdc++` with `posix` threads (section 3) or a lock of the program around each copy.

## 3. `libstdc++` with threads

With the `posix` thread model, `libstdc++` uses the `pthread` of `port/pthread` for exceptions, `static` variables, `shared_ptr`, `std::thread`, `std::mutex` and `std::condition_variable`. The generation requires a `libs-build` that accepts `--threads posix` and the `LIBS_PTHREAD_INCLUDE` variable, with the folder of `pthread.h`.

The program is compiled with `-D_GLIBCXX_GTHREAD_USE_WEAK=0`, because in a static link a weak reference to `pthread` does not bring the definition. The files `cxx_eh_globals.cpp` and `cxx_guard.cpp` are left out.

---

Copyright 2026 Insper. Licensed under the [Apache License, Version 2.0](../../LICENSE).
