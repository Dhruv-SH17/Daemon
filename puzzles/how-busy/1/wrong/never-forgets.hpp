#pragma once
#include <algorithm>
#include <cstdint>
#include <deque>

// Right answers, but it never forgets an event, so memory grows for as long as it runs.
class EventCounter {
public:
    explicit EventCounter(std::int64_t longest) { (void)longest; }

    void record(std::int64_t now) {
        times_.push_back(now);
    }

    std::uint64_t count(std::int64_t now, std::int64_t window) const {
        const auto first = std::upper_bound(times_.begin(), times_.end(), now - window);
        return static_cast<std::uint64_t>(times_.end() - first);
    }

private:
    std::deque<std::int64_t> times_;  // in time order
};
