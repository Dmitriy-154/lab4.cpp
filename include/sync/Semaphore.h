#pragma once
#include "Section.h"
#include <condition_variable>
#include <mutex>
#include <stdexcept>

struct Semaphore final : Section {
    explicit Semaphore(int initial = 1) : permits(initial) {
        if (initial < 0) throw std::invalid_argument("negative permit count");
    }

    void acquire() {
        std::unique_lock lock(state);
        available.wait(lock, [this] { return permits > 0; });
        --permits;
    }

    void release() {
        {
            std::lock_guard lock(state);
            ++permits;
        }
        available.notify_one();
    }

    void lock() override { acquire(); }
    void unlock() override { release(); }

private:
    int permits;
    std::mutex state;
    std::condition_variable available;
};
