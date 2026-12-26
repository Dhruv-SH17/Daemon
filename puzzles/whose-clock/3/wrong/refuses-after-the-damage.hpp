#pragma once
#include <algorithm>
#include <cstddef>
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
    Clocks(int machines, const std::vector<Message>& messages)
        : n_(static_cast<std::size_t>(machines)), most_(n_ * n_, kNoLimit) {
        for (std::size_t i = 0; i < n_; ++i) at(i, i) = 0;
        for (const Message& m : messages) {
            std::int64_t& limit = at(static_cast<std::size_t>(m.from), static_cast<std::size_t>(m.to));
            limit = std::min(limit, m.received - m.sent);
        }
        combine();
    }

    // Takes one more message into account. Returns false, and changes nothing, if it contradicts the others.
    bool add(const Message& m) {
        const auto from = static_cast<std::size_t>(m.from), to = static_cast<std::size_t>(m.to);
        const std::int64_t limit = m.received - m.sent;
        if (limit >= at(from, to)) return true;  // already known
        // A chain that got shorter uses the new message once: a to the sender, the message, the receiver to b.
        for (std::size_t a = 0; a < n_; ++a) {
            if (at(a, from) == kNoLimit) continue;
            const std::int64_t to_receiver = at(a, from) + limit;
            for (std::size_t b = 0; b < n_; ++b)
                if (at(to, b) != kNoLimit) at(a, b) = std::min(at(a, b), to_receiver + at(to, b));
        }
        for (std::size_t a = 0; a < n_; ++a)
            if (at(a, a) < 0) return false;
        return true;
    }

    // How far b's clock is ahead of a's. Empty if the log can't be true.
    std::optional<Range> gap(int a, int b) const {
        if (!possible_) return std::nullopt;
        const std::int64_t ahead = at(static_cast<std::size_t>(a), static_cast<std::size_t>(b));
        const std::int64_t behind = at(static_cast<std::size_t>(b), static_cast<std::size_t>(a));
        Range range;
        if (ahead != kNoLimit) range.highest = ahead;
        if (behind != kNoLimit) range.lowest = -behind;
        return range;
    }

private:
    static constexpr std::int64_t kNoLimit = INT64_MAX;  // never added to anything

    std::int64_t& at(std::size_t a, std::size_t b) { return most_[a * n_ + b]; }
    const std::int64_t& at(std::size_t a, std::size_t b) const { return most_[a * n_ + b]; }

    // Limits add up along a chain of machines, so the tightest limit is a shortest path (Floyd-Warshall).
    void combine() {
        for (std::size_t via = 0; via < n_; ++via) {
            for (std::size_t a = 0; a < n_; ++a) {
                if (at(a, via) == kNoLimit) continue;
                for (std::size_t b = 0; b < n_; ++b)
                    if (at(via, b) != kNoLimit) at(a, b) = std::min(at(a, b), at(a, via) + at(via, b));
            }
            // A clock can't be behind itself. Stop now: going round such a loop makes the numbers grow until they overflow.
            for (std::size_t a = 0; a < n_; ++a)
                if (at(a, a) < 0) {
                    possible_ = false;
                    return;
                }
        }
    }

    std::size_t n_;
    std::vector<std::int64_t> most_;  // at(a, b): the most that b's clock can be ahead of a's
    bool possible_ = true;
};
