#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

using Stamp = std::vector<std::uint64_t>;
enum class Order { Before, After, Equal, Concurrent };

class VectorClock {
public:
    VectorClock(std::size_t nodes, std::size_t self) {
        (void)nodes, (void)self;  // TODO
    }
    Stamp tick() {
        return {};  // TODO
    }
    Stamp receive(const Stamp& sent) {
        (void)sent;  // TODO
        return {};
    }
};

inline Order compare(const Stamp& a, const Stamp& b) {
    (void)a, (void)b;  // TODO
    return Order::Equal;
}
