#pragma once
#include "Section.h"
#include <atomic>

struct SpinLock final : Section {
    void lock() override {
        // Пока флаг занят, только читаем его, не перезаписывая на каждой попытке.
        do {
            while (held.test(std::memory_order_relaxed)) {}
        } while (held.test_and_set(std::memory_order_acquire));
    }

    void unlock() override {
        held.clear(std::memory_order_release);
    }

private:
    std::atomic_flag held = ATOMIC_FLAG_INIT;
};
