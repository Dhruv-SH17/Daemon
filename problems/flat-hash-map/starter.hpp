#pragma once
#include <cstddef>
#include <cstdint>

// Provided. Spreads ids that share their low bits.
struct IdHash {
    std::size_t operator()(std::uint64_t id) const {
        id ^= id >> 32;
        id *= 0x9E3779B97F4A7C15ull;
        return static_cast<std::size_t>(id ^ (id >> 32));
    }
};

template <class V, class Hash = IdHash>
class OrderMap {
public:
    // Can hold `expected` entries without growing.
    explicit OrderMap(std::size_t expected = 0) {
        // TODO
        (void)expected;
    }

    // Returns false, and changes nothing, if the id is already present.
    bool insert(std::uint64_t id, V value) {
        // TODO
        (void)id;
        (void)value;
        return false;
    }

    // Returns nullptr if the id is absent.
    V* find(std::uint64_t id) {
        // TODO
        (void)id;
        return nullptr;
    }
    const V* find(std::uint64_t id) const {
        // TODO
        (void)id;
        return nullptr;
    }

    // Returns false if the id is absent.
    bool erase(std::uint64_t id) {
        // TODO
        (void)id;
        return false;
    }

    std::size_t size() const {
        // TODO
        return 0;
    }

    // Number of slots: a power of two, at least 8.
    std::size_t capacity() const {
        // TODO
        return 0;
    }

private:
    // TODO: storage
};
