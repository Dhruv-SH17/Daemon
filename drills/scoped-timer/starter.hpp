#pragma once
#include <chrono>
#include <cstdint>

template <class Clock = std::chrono::steady_clock>
class ScopedTimer {
public:
    explicit ScopedTimer(std::int64_t& total_ns) {
        (void)total_ns;  // TODO
    }

    void stop() {}  // TODO

    // TODO: the destructor, and what moving and copying should do
};
