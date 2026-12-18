#include "sync.h"
#include "sync/Mutex.h"
#include "sync/Semaphore.h"
#include "sync/Barrier.h"
#include "sync/SpinLock.h"
#include "sync/SpinWait.h"
#include "sync/Monitor.h"
#include <memory>
#include <optional>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <latch>
#include <random>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {
void validate(int mode, int threads, int iterations) {
    if (mode < 0 || mode > 5 || threads < 1 || threads > 64 ||
        iterations < 1 || iterations > 10000000)
        throw std::invalid_argument("mode 0..5, threads 1..64, iterations 1..10000000 required");
}
std::uint64_t valueAt(int thread, int step) {
    return 33 + (static_cast<std::uint64_t>(thread) * 17 + step) % 94;
}

// Барьер синхронизирует весь раунд, для него не нужен lock/unlock.
std::unique_ptr<Section> makeSection(int mode) {
    switch (mode) {
        case 0: return std::make_unique<Mutex>();
        case 1: return std::make_unique<Semaphore>(1);
        case 2: return nullptr;
        case 3: return std::make_unique<SpinLock>();
        case 4: return std::make_unique<SpinWait>();
        case 5: return std::make_unique<Monitor>();
        default: throw std::invalid_argument("unknown mode");
    }
}
}

const char* modeName(int mode) {
    static const char* names[] = {"mutex", "semaphore", "barrier", "spinlock", "spinwait", "monitor"};
    if (mode < 0 || mode > 5) throw std::invalid_argument("unknown synchronization mode");
    return names[mode];
}
int modeNumber(const std::string& name) {
    for (int i = 0; i < 6; ++i) if (name == modeName(i)) return i;
    throw std::invalid_argument("use mutex, semaphore, barrier, spinlock, spinwait or monitor");
}
std::uint64_t syncWorkload(int mode, int threads, int iterations) {
    validate(mode, threads, iterations);
    std::uint64_t total = 0;
    auto section = makeSection(mode);
    std::vector<std::uint64_t> slots(threads);
    auto collect = [&]() noexcept {
        for (auto value : slots) total += value;
    };
    std::optional<Barrier> barrier;
    if (!section) barrier.emplace(threads, collect);
    std::latch ready(threads), start(1);
    bool cancelled = false;
    std::vector<std::jthread> workers;
    workers.reserve(threads);
    try {
        for (int id = 0; id < threads; ++id) {
            workers.emplace_back([&, id] {
                ready.count_down(); start.wait();
                if (cancelled) return;
                for (int step = 0; step < iterations; ++step) {
                    const auto value = valueAt(id, step);
                    if (barrier) {
                        slots[id] = value;
                        barrier->wait();
                    } else {
                        std::lock_guard<Section> lock(*section);
                        total += value;
                    }
                }
            });
        }
    } catch (...) {
        cancelled = true;
        start.count_down();
        throw;
    }
    ready.wait(); start.count_down();
    for (auto& worker : workers) worker.join();
    return total;
}
extern "C" long long lab4_sync_workload(int mode, int threads, int iterations) {
    try { return static_cast<long long>(syncWorkload(mode, threads, iterations)); }
    catch (...) { return -1; }
}
void runRace(int mode, int threads, int length) {
    validate(mode, threads, length);
    if (length > 80) throw std::invalid_argument("race length must be 1..80");
    std::vector<std::string> symbols(threads, std::string(length, ' '));
    std::mt19937 random(42);
    std::uniform_int_distribution<int> ascii(33, 126);
    for (auto& row : symbols) for (auto& symbol : row) symbol = static_cast<char>(ascii(random));
    std::vector<std::atomic<int>> position(threads);
    for (auto& item : position) item.store(0);
    std::atomic<int> winner{-1}, completed{0};
    std::latch ready(threads), start(1);
    std::optional<Barrier> barrier;
    auto section = makeSection(mode);
    if (!section) barrier.emplace(threads);
    auto advance = [&](int id, int step) {
        position[id].store(step + 1);
        if (step + 1 == length) {
            int unset = -1; winner.compare_exchange_strong(unset, id);
        }
    };
    bool cancelled = false;
    std::vector<std::jthread> workers;
    workers.reserve(threads);
    try {
        for (int id = 0; id < threads; ++id) workers.emplace_back([&, id] {
            std::mt19937 generator(42 + id);
            std::uniform_int_distribution<int> delay(10, 35);
            ready.count_down(); start.wait();
            if (cancelled) return;
            for (int step = 0; step < length; ++step) {
                std::this_thread::sleep_for(std::chrono::milliseconds(delay(generator)));
                if (barrier) { advance(id, step); barrier->wait(); }
                else { std::lock_guard<Section> lock(*section); advance(id, step); }
            }
            ++completed;
        });
    } catch (...) {
        cancelled = true;
        start.count_down(); throw;
    }
    ready.wait(); start.count_down();
    std::cout << "\033[2J\033[H";
    auto show = [&] {
        std::cout << "\033[HASCII race: " << modeName(mode) << "  threads=" << threads << '\n';
        for (int id = 0; id < threads; ++id) {
            const int progress = position[id].load();
            std::cout << "\033[2K" << id + 1 << " |" << symbols[id].substr(0, progress)
                      << std::string(length - progress, '.') << "| " << progress << '/' << length << '\n';
        }
        std::cout.flush();
    };
    while (completed.load() != threads) { show(); std::this_thread::sleep_for(std::chrono::milliseconds(40)); }
    for (auto& worker : workers) worker.join();
    show(); std::cout << "Winner: thread " << winner.load() + 1 << "\nAll threads joined\n";
}
void compareSync(int threads, int iterations, int repeats) {
    validate(0, threads, iterations);
    if (repeats < 1 || repeats > 30) throw std::invalid_argument("repeats must be 1..30");
    std::uint64_t expected = 0;
    for (int id = 0; id < threads; ++id)
        for (int step = 0; step < iterations; ++step) expected += valueAt(id, step);
    std::cout << "threads=" << threads << " iterations=" << iterations << " repeats=" << repeats
              << "\nmode mean_ms checksum valid\n" << std::fixed << std::setprecision(3);
    for (int mode = 0; mode < 6; ++mode) {
        syncWorkload(mode, threads, 100);
        double sum = 0;
        for (int repeat = 0; repeat < repeats; ++repeat) {
            const auto began = std::chrono::steady_clock::now();
            const auto value = syncWorkload(mode, threads, iterations);
            sum += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - began).count();
            if (value != expected) throw std::runtime_error("synchronization checksum mismatch");
        }
        std::cout << modeName(mode) << ' ' << sum / repeats << ' ' << expected << " YES\n";
    }
}
