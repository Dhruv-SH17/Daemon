#pragma once
#include <cstdint>

struct Result {
    std::uint64_t missing = 0;
    std::uint16_t skip = 0;
    std::uint16_t take = 0;
};

class SequenceTracker {
public:
    explicit SequenceTracker(std::uint64_t first) : next_(first) {}

    Result on_packet(std::uint64_t first, std::uint16_t count) {
        if (count == 0) return {};
        const std::uint64_t end = first + count;  // one past the last message
        if (end < next_ || (end == next_ && first < next_)) return {0, count, 0};

        Result r;
        if (first >= next_) {
            r.missing = first - next_;
            r.take = count;
        } else {
            r.skip = static_cast<std::uint16_t>(next_ - first);
            r.take = static_cast<std::uint16_t>(count - r.skip);
        }
        next_ = end;
        return r;
    }

    std::uint64_t next() const { return next_; }

private:
    std::uint64_t next_;
};
