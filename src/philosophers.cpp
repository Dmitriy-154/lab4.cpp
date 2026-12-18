#include "philosophers.h"
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <iostream>
#include <latch>
#include <mutex>
#include <stdexcept>
#include <thread>
namespace {
// Monitor: mutex protects the states; the queue serves hungry philosophers in FIFO order.
class Table {
public:
    explicit Table(int count) : eating_(count, false), meals_(count, 0) {}
    void take(int id) {
        std::unique_lock<std::mutex> lock(mutex_);
        queue_.push_back(id);
        changed_.wait(lock, [&] {
            const int n = static_cast<int>(eating_.size());
            return queue_.front() == id && !eating_[(id+n-1)%n] && !eating_[(id+1)%n];
        });
        queue_.pop_front();
        eating_[id] = true;
        changed_.notify_all();
    }
    void put(int id) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            eating_[id] = false;
            ++meals_[id];
        }
        changed_.notify_all();
    }
    std::vector<int> result() const { return meals_; } // Called after join.
private:
    std::mutex mutex_;
    std::condition_variable changed_;
    std::deque<int> queue_;
    std::vector<bool> eating_;
    std::vector<int> meals_;
};
}
std::vector<int> dine(int count, int meals, int pauseMs, bool verbose) {
    if (count < 2 || count > 64 || meals < 1 || meals > 10000 || pauseMs < 0 || pauseMs > 1000)
        throw std::invalid_argument("philosophers: N 2..64, meals 1..10000, pause 0..1000 ms");
    Table table(count);
    std::mutex output;
    std::latch start(1);
    std::vector<std::jthread> workers;
    workers.reserve(count);
    try {
        for (int id = 0; id < count; ++id) workers.emplace_back([&, id] {
            start.wait();
            for (int round = 0; round < meals; ++round) {
                std::this_thread::sleep_for(std::chrono::milliseconds(pauseMs));
                table.take(id);
                if (verbose) {
                    std::lock_guard<std::mutex> lock(output);
                    std::cout << "Philosopher " << id+1 << " eats, meal " << round+1 << '\n';
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(pauseMs));
                table.put(id);
            }
        });
    } catch (...) { start.count_down(); throw; }
    start.count_down();
    for (auto& worker : workers) worker.join();
    const auto result = table.result();
    if (verbose) {
        std::cout << "Meals per philosopher:\n";
        for (int id = 0; id < count; ++id) std::cout << id+1 << ": " << result[id] << '\n';
        std::cout << "All threads joined. Each philosopher completed " << meals << " meals.\n";
    }
    return result;
}
