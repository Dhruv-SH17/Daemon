#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

struct Message {
    int from, to;           // machine numbers
    std::int64_t sent;      // read from the sender's clock
    std::int64_t received;  // read from the receiver's clock
};

struct Range {
    std::optional<std::int64_t> lowest, highest;  // empty: no limit on that side
    bool operator==(const Range&) const = default;
};

class Clocks {
public:
    Clocks(int /*machines*/, const std::vector<Message>& messages) {
        for (const Message& m : messages) {
            // The receiver is ahead of the sender by at most this much, however quick the message was.
            const std::int64_t most = m.received - m.sent;
            if (m.from == 0)
                one_ahead_.highest = one_ahead_.highest ? std::min(*one_ahead_.highest, most) : most;
            else
                one_ahead_.lowest = one_ahead_.lowest ? std::max(*one_ahead_.lowest, -most) : -most;
        }
    }

    // How far b's clock is ahead of a's. Empty if the log can't be true.
    std::optional<Range> gap(int a, int b) const {
        const auto [lowest, highest] = one_ahead_;
        if (lowest && highest && *lowest > *highest) return std::nullopt;
        if (a == b) return Range{0, 0};
        if (a == 0) return one_ahead_;
        Range zero_ahead;
        if (highest) zero_ahead.lowest = -*highest;
        if (lowest) zero_ahead.highest = -*lowest;
        return zero_ahead;
    }

private:
    Range one_ahead_{0, std::nullopt};  // how far clock 1 is ahead of clock 0
};
