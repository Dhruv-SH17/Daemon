#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>

template <std::size_t Shards>
class ShardedCounter {
public:
    void add(std::size_t shard, std::uint64_t n) {
        (void)shard; (void)n;  // TODO
    }

    std::uint64_t total() const { return 0; }  // TODO

    const void* address(std::size_t shard) const { return &counts_[shard]; }

private:
    std::atomic<std::uint64_t> counts_[Shards]{};
};
