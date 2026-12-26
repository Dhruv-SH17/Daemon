#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
#include <span>
#include <vector>

// Replays one machine after another, so time goes backwards and old events push out new ones.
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
        std::vector<Group> groups;
        for (const EventCounter& m : machines) {
            std::vector<Group> own;
            m.append_groups(own);
            groups.insert(groups.end(), own.rbegin(), own.rend());  // each machine's groups are in order
        }
        EventCounter all(0);
        for (const Group& g : groups) all.record_many(g.time, g.events);
        return all;
    }

private:
    struct Group { std::int64_t time; std::uint64_t events; };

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

    // The history as groups of events. Half of each group goes at each end of the time it covers.
    void append_groups(std::vector<Group>& out) const {
        std::uint64_t newer = 0;  // the oldest event reached so far, or 0 at the start
        std::int64_t newer_time = 0;
        const auto add = [&](std::uint64_t older, std::int64_t older_time) {
            const std::uint64_t events = newer - older;
            out.push_back({newer_time, events - events / 2});
            if (events / 2) out.push_back({older_time, events / 2});
        };
        for (int i = 0; i < levels; ++i) {
            const std::uint64_t made = total_ >> i;
            for (std::uint64_t k = 0; k < std::min(made, kept); ++k) {
                const std::uint64_t event = (made - k) << i;
                const std::int64_t time = marks_[i][(made - k) % kept];
                if (newer && event >= newer) continue;  // a finer level had this part
                if (newer) add(event, time);
                newer = event, newer_time = time;
            }
        }
        if (newer) add(0, std::numeric_limits<std::int64_t>::min());
    }

    static constexpr int levels = 40;
    static constexpr std::uint64_t kept = 21;
    std::uint64_t total_ = 0;
    std::int64_t marks_[levels][kept] = {};
};
