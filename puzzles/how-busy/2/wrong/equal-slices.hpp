#pragma once
#include <cstdint>

// Divides the longest window into 500 equal slices of time, and counts the events in each.
class EventCounter {
public:
    explicit EventCounter(std::int64_t longest) : width_(longest / (slices - 2) + 1) {}
    void record(std::int64_t now) {
        Slice& s = slices_[now / width_ % slices];
        if (s.number != now / width_) s = {now / width_, 0};
        ++s.events;
    }
    std::uint64_t count(std::int64_t now, std::int64_t window) const {
        std::uint64_t sum = 0;
        for (const Slice& s : slices_)
            if ((s.number + 1) * width_ - 1 > now - window) sum += s.events;
        return sum;
    }

private:
    static constexpr std::int64_t slices = 500;
    struct Slice { std::int64_t number = -1; std::uint64_t events = 0; };
    std::int64_t width_;
    Slice slices_[slices];
};
