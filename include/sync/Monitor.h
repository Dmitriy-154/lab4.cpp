#pragma once
#include "Section.h"
#include <condition_variable>
#include <mutex>
#include <thread>
#include <stdexcept>

// Монитор запоминает владельца и разрешает ему повторный вход.
struct Monitor final : Section {
    void lock() override {
        const auto me = std::this_thread::get_id();
        std::unique_lock lock(state);
        available.wait(lock, [&] { return depth == 0 || owner == me; });
        owner = me;
        ++depth;
    }

    void unlock() override {
        std::unique_lock lock(state);
        if (owner != std::this_thread::get_id())
            throw std::logic_error("monitor exit by non-owner");
        if (--depth == 0) {
            owner = {};
            lock.unlock();
            available.notify_one();
        }
    }

private:
    std::mutex state;
    std::condition_variable available;
    std::thread::id owner;
    unsigned depth = 0;
};
