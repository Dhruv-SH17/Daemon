#pragma once
#include <cstdint>

class Summary {
public:
    void add(std::uint64_t id) { ++count_, sum_ += id, xor_ ^= id; }
    void remove(std::uint64_t id) { --count_, sum_ -= id, xor_ ^= id; }
    bool same(const Summary& other) const { return count_ == other.count_ && sum_ == other.sum_ && xor_ == other.xor_; }

private:
    std::uint64_t count_ = 0, sum_ = 0, xor_ = 0;
};
