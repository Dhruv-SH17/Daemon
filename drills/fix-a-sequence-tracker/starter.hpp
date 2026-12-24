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

    // TODO: find the bugs. This works while packets are neither lost, repeated nor regrouped.
    Result on_packet(std::uint64_t first, std::uint16_t count) {
        if (count == 0) return {};
        if (first < next_) return {0, count, 0};
        Result r;
        r.missing = first - next_;
        r.take = count;
        next_ = first + count;
        return r;
    }

    std::uint64_t next() const { return next_; }

private:
    std::uint64_t next_;
};
