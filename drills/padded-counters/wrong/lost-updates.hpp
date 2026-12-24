#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>

template <std::size_t Shards>
class ShardedCounter {
public:
    void add(std::size_t shard, std::uint64_t n) {
        auto& c = shards_[shard].count;
        c.store(c.load(std::memory_order_relaxed) + n, std::memory_order_relaxed);
    }

    std::uint64_t total() const {
        std::uint64_t sum = 0;
        for (const Shard& s : shards_) sum += s.count.load(std::memory_order_relaxed);
        return sum;
    }

    const void* address(std::size_t shard) const { return &shards_[shard].count; }

private:
    struct alignas(64) Shard {  // the alignment also rounds the size up to 64
        std::atomic<std::uint64_t> count{0};
    };
    Shard shards_[Shards];
};
