#pragma once
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

// Spreads the key's bits, so that sequential ids don't matter.
inline std::uint64_t mix(std::uint64_t x) {
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    return x;
}

template <class V>
class ChainedMap {
public:
    ChainedMap() = default;
    ChainedMap(const ChainedMap&) = delete;
    ChainedMap& operator=(const ChainedMap&) = delete;

    bool insert(std::uint64_t key, V value) {
        (void)key; (void)value;  // TODO
        return false;
    }

    V* find(std::uint64_t key) {
        (void)key;  // TODO
        return nullptr;
    }

    bool erase(std::uint64_t key) {
        (void)key;  // TODO
        return false;
    }

    std::size_t size() const { return 0; }     // TODO
    std::size_t buckets() const { return 0; }  // TODO
};
