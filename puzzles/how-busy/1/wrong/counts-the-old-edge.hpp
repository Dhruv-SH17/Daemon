#pragma once
#include <algorithm>
#include <cstdint>
#include <deque>

// Counts an event that is exactly `window` old.
class EventCounter {
public:
    explicit EventCounter(std::int64_t longest) : longest_(longest) {}

    void record(std::int64_t now) {
        // Too old for even the longest window, now and from now on.
        while (!times_.empty() && times_.front() < now - longest_) times_.pop_front();
        times_.push_back(now);
    }

    std::uint64_t count(std::int64_t now, std::int64_t window) const {
        const auto first = std::lower_bound(times_.begin(), times_.end(), now - window);
        return static_cast<std::uint64_t>(times_.end() - first);
    }

private:
    std::int64_t longest_;
    std::deque<std::int64_t> times_;  // in time order
};
