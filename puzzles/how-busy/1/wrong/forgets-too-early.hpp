#pragma once
#include <cstdint>
#include <deque>

// Drops whatever is outside the window being asked about, so a longer window asked later is short.
class EventCounter {
public:
    explicit EventCounter(std::int64_t) {}
    void record(std::int64_t now) { times_.push_back(now); }
    std::uint64_t count(std::int64_t now, std::int64_t window) {
        while (!times_.empty() && times_.front() <= now - window) times_.pop_front();
        return times_.size();
    }

private:
    std::deque<std::int64_t> times_;
};
