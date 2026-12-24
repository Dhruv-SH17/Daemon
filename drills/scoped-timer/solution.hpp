#pragma once
#include <chrono>
#include <cstdint>
#include <utility>

template <class Clock = std::chrono::steady_clock>
class ScopedTimer {
public:
    explicit ScopedTimer(std::int64_t& total_ns) : total_(&total_ns), start_(Clock::now()) {}

    ScopedTimer(ScopedTimer&& other) noexcept
        : total_(std::exchange(other.total_, nullptr)), start_(other.start_) {}
    ScopedTimer& operator=(ScopedTimer&&) = delete;  // also disables copying

    ~ScopedTimer() { stop(); }

    void stop() {
        if (!total_) return;
        const auto elapsed = Clock::now() - start_;
        *std::exchange(total_, nullptr) += std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count();
    }

private:
    std::int64_t* total_;  // null once there's nothing left to record
    typename Clock::time_point start_;
};
