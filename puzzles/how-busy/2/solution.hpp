#pragma once
#include <algorithm>
#include <cstdint>

// Events are numbered from 1. Level i keeps the times of the last `kept` events whose number divides by 2^i.
class EventCounter {
public:
    explicit EventCounter(std::int64_t) {}

    void record(std::int64_t now) {
        ++total_;
        for (int i = 0; i < levels; ++i) {
            marks_[i][(total_ >> i) % kept] = now;
            if (total_ >> i & 1) break;  // doesn't divide by the next power of two
        }
    }

    std::uint64_t count(std::int64_t now, std::int64_t window) const {
        const std::int64_t cutoff = now - window;
        for (int i = 0; i < levels; ++i) {
            const std::uint64_t made = total_ >> i, have = std::min(made, kept);
            std::uint64_t inside = 0;
            while (inside < have && marks_[i][(made - inside) % kept] > cutoff) ++inside;
            if (inside == kept && made > kept) continue;  // doesn't reach back far enough

            // Everything up to event number `outside` is out, and fewer than 2^i after it are in doubt.
            const std::uint64_t outside = (made - inside) << i, most = total_ - outside;
            return most - std::min(most, (std::uint64_t{1} << i) - 1) / 2;
        }
        return total_;
    }

private:
    static constexpr int levels = 40;
    static constexpr std::uint64_t kept = 21;
    std::uint64_t total_ = 0;
    std::int64_t marks_[levels][kept] = {};
};
