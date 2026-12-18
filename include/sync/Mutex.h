#pragma once
#include "Section.h"
#include <atomic>

// Каждый поток получает номер и ждёт своей очереди.
struct Mutex final : Section {
    void lock() override {
        const unsigned mine = next.fetch_add(1);
        unsigned current = serving.load();
        while (current != mine) {
            serving.wait(current);
            current = serving.load();
        }
    }

    void unlock() override {
        ++serving;
        // Пробудить нужно именно следующего по номеру, а не произвольного.
        serving.notify_all();
    }

private:
    std::atomic<unsigned> next{0};
    std::atomic<unsigned> serving{0};
};
