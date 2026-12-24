#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

using Stamp = std::vector<std::uint64_t>;
enum class Order { Before, After, Equal, Concurrent };

class VectorClock {
public:
    VectorClock(std::size_t nodes, std::size_t self) : known_(nodes), self_(self) {}

    Stamp tick() {
        ++known_[self_];
        return known_;
    }

    Stamp receive(const Stamp& sent) {
        for (std::size_t i = 0; i < known_.size(); ++i) known_[i] = i == self_ ? known_[i] : sent[i];
        return tick();
    }

private:
    Stamp known_;  // events known on each node
    std::size_t self_;
};

inline Order compare(const Stamp& a, const Stamp& b) {
    bool a_ahead = false, b_ahead = false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        a_ahead |= a[i] > b[i];
        b_ahead |= b[i] > a[i];
    }
    if (a_ahead && b_ahead) return Order::Concurrent;
    if (a_ahead) return Order::After;
    return b_ahead ? Order::Before : Order::Equal;
}
