#pragma once
#include <cstdint>

// Slices get wider with age, but they're slices of time, so a burst still fits inside one.
class EventCounter {
public:
    explicit EventCounter(std::int64_t) {}
    void record(std::int64_t now) {
        for (int i = 0; i < levels; ++i) {
            Slice& s = slices_[i][(now >> i) % kept];
            if (s.number != now >> i) s = {now >> i, 0};
            ++s.events;
        }
    }
    std::uint64_t count(std::int64_t now, std::int64_t window) const {
        const std::int64_t first = now - window + 1;
        for (int i = 0; i < levels; ++i) {
            if (i + 1 < levels && (now >> i) - (first >> i) >= kept) continue;
            std::uint64_t sum = 0;
            for (const Slice& s : slices_[i]) {
                if (s.number > first >> i) sum += s.events;
                if (s.number == first >> i) sum += first & ((std::int64_t{1} << i) - 1) ? s.events / 2 : s.events;
            }
            return sum;
        }
        return 0;
    }

private:
    static constexpr int levels = 50, kept = 10;
    struct Slice { std::int64_t number = -1; std::uint64_t events = 0; };
    Slice slices_[levels][kept];
};
