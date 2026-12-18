#pragma once

// Общий интерфейс для механизмов, ограничивающих вход в критическую секцию.
struct Section {
    virtual void lock() = 0;
    virtual void unlock() = 0;
    virtual ~Section() = default;
};
