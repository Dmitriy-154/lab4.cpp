#pragma once
#include "Section.h"
#include <atomic>
#include <chrono>
#include <thread>

// При конкуренции увеличиваем паузу от 1 до 16 микросекунд.
struct SpinWait final : Section {
    void lock() override {
        int retries = 0;
        int delay = 1;
        bool expected = false;
        while (!held.compare_exchange_weak(expected, true, std::memory_order_acquire,
                                           std::memory_order_relaxed)) {
            expected = false;
            if (retries < 8) {
                ++retries;
                std::this_thread::yield();
            } else {
                std::this_thread::sleep_for(std::chrono::microseconds(delay));
                if (delay < 16) delay *= 2;
            }
        }
    }

    void unlock() override {
        held.store(false, std::memory_order_release);
    }

private:
    std::atomic<bool> held{false};
};
