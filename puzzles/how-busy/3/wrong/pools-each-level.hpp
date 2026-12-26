#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

// Pools the times at each level and keeps the newest, as if every machine numbered its events together.
class EventCounter {
public:
    explicit EventCounter(std::int64_t) {}

    void record(std::int64_t now) { record_many(now, 1); }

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

    static EventCounter merge(std::span<const EventCounter> machines) {
        EventCounter all(0);
        for (const EventCounter& m : machines) all.total_ += m.total_;
        for (int i = 0; i < levels; ++i) {
            std::vector<std::int64_t> times;
            for (const EventCounter& m : machines)
                for (std::uint64_t k = 0; k < std::min(m.total_ >> i, kept); ++k) times.push_back(m.marks_[i][((m.total_ >> i) - k) % kept]);
            std::sort(times.rbegin(), times.rend());
            const std::uint64_t made = all.total_ >> i;
            for (std::uint64_t k = 0; k < std::min(made, kept); ++k)
                all.marks_[i][(made - k) % kept] = k < times.size() ? times[k] : std::numeric_limits<std::int64_t>::min();
        }
        return all;
    }

private:
    void record_many(std::int64_t now, std::uint64_t events) {
        const std::uint64_t before = total_;
        total_ += events;
        for (int i = 0; i < levels; ++i) {
            const std::uint64_t made = total_ >> i;
            std::uint64_t mark = before >> i;
            if (mark == made) break;  // no event here divides by 2^i, so none divides by more
            if (made - mark > kept) mark = made - kept;
            while (mark < made) marks_[i][++mark % kept] = now;
        }
    }

    static constexpr int levels = 40;
    static constexpr std::uint64_t kept = 21;
    std::uint64_t total_ = 0;
    std::int64_t marks_[levels][kept] = {};
};
