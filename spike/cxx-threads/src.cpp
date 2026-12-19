// RV32_EXT: M, C, Zicsr
//
// std::thread, std::mutex, std::condition_variable e std::call_once da
// libstdc++ de threads posix sobre o FreeRTOS, com static local, exceção,
// thread_local com destrutor, shared_ptr, shared_mutex e esperas com prazo. O
// programa termina com código 0 quando tudo confere.
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <exception>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <stdexcept>
#include <thread>

// A libstdc++ sem threads, como a que o clang-tidy enxerga na imagem, não
// declara std::thread: nela o programa só devolve falha.
#ifndef _GLIBCXX_HAS_GTHREADS

int main() { return 2; }

#else

namespace {

using std::chrono::milliseconds;

constexpr int kThreads = 3;
constexpr int kRounds = 200;

std::mutex lock;
std::recursive_mutex recursive_lock;
std::shared_mutex shared_lock_of_total;
std::condition_variable finished;
std::once_flag once;
std::once_flag failing_once;
std::shared_ptr<int> shared;
int total;
int ready;
int initializations;
int constructions;
int destructions;
int attempts;
int failures;

void Expect(bool condition, const char* what) {
    if (!condition) {
        std::printf("FAIL %s\n", what);
        failures++;
    }
}

// Construção lenta, para outra thread chegar no meio dela.
struct Slow {
    Slow() {
        constructions++;
        std::this_thread::sleep_for(milliseconds(2));
    }
    int value{42};
};

int StaticValue() {
    static Slow slow;
    return slow.value;
}

// Conta as destruições das variáveis thread_local.
struct Guard {
    int id{0};
    ~Guard() {
        std::lock_guard<std::mutex> guard(lock);
        destructions++;
    }
};

// Bloqueia no destrutor, durante o desenrolar, com só esta exceção em voo.
struct Probe {
    ~Probe() {
        std::this_thread::sleep_for(milliseconds(1));
        Expect(std::uncaught_exceptions() == 1, "uncaught_exceptions");
    }
};

// Sem expansão em linha, para o desenrolar passar por um quadro próprio; a
// norma não tem o atributo.
[[gnu::noinline]] void Throw(int id) {
    Probe probe;
    throw id;
}

void Rethrow(int id) {
    for (int round = 0; round < 20; round++) {
        try {
            try {
                Throw(id);
            } catch (int) {
                std::this_thread::sleep_for(milliseconds(id));
                throw;
            }
        } catch (int caught) {
            Expect(caught == id, "exception of the thread");
        }
    }
}

void Worker(int id) {
    thread_local Guard local;
    local.id = id;
    std::call_once(once, [] { initializations++; });
    Expect(StaticValue() == 42, "static local");
    for (int round = 0; round < kRounds; round++) {
        std::shared_ptr<int> copy = shared;
    }
    Rethrow(id);
    for (int round = 0; round < kRounds; round++) {
        std::lock_guard<std::mutex> guard(lock);
        int seen = total;
        if ((round % 8) == 0) {
            std::this_thread::yield();
        }
        total = seen + 1;
    }
    {
        std::shared_lock<std::shared_mutex> reader(shared_lock_of_total);
        std::this_thread::yield();
    }
    Expect(local.id == id, "thread_local of the thread");
    std::lock_guard<std::mutex> guard(lock);
    ready++;
    finished.notify_all();
}

// A primeira inicialização lança, e a seguinte roda de novo.
void TestFailingOnce() {
    auto initialize = [] {
        if (++attempts == 1) {
            throw std::runtime_error("first attempt");
        }
    };
    bool thrown = false;
    try {
        std::call_once(failing_once, initialize);
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    std::call_once(failing_once, initialize);
    std::call_once(failing_once, initialize);
    Expect(thrown && attempts == 2, "call_once after an exception");
}

void TestTimeouts() {
    std::unique_lock<std::mutex> guard(lock);
    auto start = std::chrono::steady_clock::now();
    bool notified =
        finished.wait_for(guard, milliseconds(3), [] { return false; });
    Expect(!notified, "wait_for times out");
    Expect(std::chrono::steady_clock::now() - start >= milliseconds(3),
           "wait_for waited");
    std::lock_guard<std::recursive_mutex> first(recursive_lock);
    std::lock_guard<std::recursive_mutex> second(recursive_lock);
}

}  // namespace

int main() {
    shared = std::make_shared<int>(1);
    std::thread threads[kThreads];
    for (int id = 0; id < kThreads; id++) {
        threads[id] = std::thread(Worker, id + 1);
    }
    {
        std::unique_lock<std::mutex> guard(lock);
        finished.wait(guard, [] { return ready == kThreads; });
    }
    for (auto& thread : threads) {
        thread.join();
    }
    Expect(total == kThreads * kRounds, "mutex protects the counter");
    Expect(initializations == 1, "call_once");
    Expect(constructions == 1, "static local built once");
    Expect(destructions == kThreads, "thread_local destructors");
    Expect(shared.use_count() == 1, "shared_ptr count");
    TestFailingOnce();
    TestTimeouts();
    std::printf("c++ threads: %d failures\n", failures);
    return failures == 0 ? 0 : 1;
}

#endif
