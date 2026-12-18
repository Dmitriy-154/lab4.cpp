#pragma once
#include <condition_variable>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <utility>

// Барьер работает по раундам. Завершение раунда выполняет последний поток.
struct Barrier {
    explicit Barrier(int count, std::function<void()> finish = {})
        : size(count), finishRound(std::move(finish)) {
        if (size <= 0) throw std::invalid_argument("invalid participant count");
    }

    void wait() {
        std::unique_lock lock(state);
        const unsigned round = generation;
        if (++arrived < size) {
            changed.wait(lock, [&] { return generation != round; });
            return;
        }
        if (finishRound) finishRound();
        arrived = 0;
        ++generation;
        lock.unlock();
        changed.notify_all();
    }

private:
    const int size;
    int arrived = 0;
    unsigned generation = 0;
    std::function<void()> finishRound;
    std::mutex state;
    std::condition_variable changed;
};
