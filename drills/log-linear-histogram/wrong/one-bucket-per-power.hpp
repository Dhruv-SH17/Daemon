#pragma once
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>

class LatencyHistogram {
public:
    void record(std::uint64_t value) {
        ++counts_[index(value < 32 ? value : std::bit_floor(value))];
        ++count_;
    }

    std::uint64_t count() const { return count_; }

    std::uint64_t percentile(int permille) const {
        const std::uint64_t rank = (count_ * static_cast<std::uint64_t>(permille) + 999) / 1000;
        std::uint64_t seen = 0;
        for (std::size_t i = 0; i < kBuckets; ++i) {
            seen += counts_[i];
            if (seen >= rank && seen > 0) return highest(i);
        }
        return 0;
    }

    void merge(const LatencyHistogram& other) {
        for (std::size_t i = 0; i < kBuckets; ++i) counts_[i] += other.counts_[i];
        count_ += other.count_;
    }

private:
    static constexpr int kBits = 5;
    static constexpr std::uint64_t kSub = 1u << kBits;       // buckets per power of two
    static constexpr std::size_t kBuckets = kSub * (64 - kBits + 1);

    static std::size_t index(std::uint64_t v) {
        if (v < kSub) return v;
        const int shift = std::bit_width(v) - 1 - kBits;     // brings v into [kSub, 2 * kSub)
        return static_cast<std::size_t>(shift) * kSub + (v >> shift);
    }

    static std::uint64_t highest(std::size_t i) {
        if (i < kSub) return i;
        const std::size_t shift = i / kSub - 1;
        // One less than where the next bucket starts. It wraps to 2^64 - 1 for the last bucket.
        return ((i % kSub + kSub + 1) << shift) - 1;
    }

    std::array<std::uint64_t, kBuckets> counts_{};
    std::uint64_t count_ = 0;
};
