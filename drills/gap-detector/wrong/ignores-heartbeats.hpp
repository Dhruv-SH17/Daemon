#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>

struct Range { std::uint64_t first; std::uint64_t last; };  // both ends inclusive

struct Decision {
    std::uint32_t skip = 0;    // messages at the start of the packet that you already have
    std::uint32_t apply = 0;   // new messages, which follow the skipped ones
    std::optional<Range> gap;  // messages missed before this packet
};

class SequenceTracker {
public:
    explicit SequenceTracker(std::uint64_t next) : next_(next) {}

    Decision on_packet(std::uint64_t first, std::uint32_t count) {
        Decision d;
        if (count == 0) return d;
        const std::uint64_t end = first + count;  // one past the last message
        if (first > next_) d.gap = Range{next_, first - 1};
        if (first < next_) d.skip = static_cast<std::uint32_t>(std::min<std::uint64_t>(next_ - first, count));
        d.apply = count - d.skip;
        next_ = std::max(next_, end);
        return d;
    }

    std::uint64_t next_seq() const { return next_; }

private:
    std::uint64_t next_;
};
