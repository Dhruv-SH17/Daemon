#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

template <std::size_t N>
struct Leaf {
    static_assert(N >= 4 && N % 2 == 0);
    std::array<std::int64_t, N> keys;  // the first count are used, in ascending order
    std::size_t count = 0;
};

template <std::size_t N>
std::size_t count_less(const Leaf<N>& leaf, std::int64_t key) {
    (void)leaf; (void)key;  // TODO
    return 0;
}

enum class Inserted { yes, already_there, split };

template <std::size_t N>
Inserted insert(Leaf<N>& leaf, std::int64_t key, Leaf<N>& right) {
    (void)leaf; (void)key; (void)right;  // TODO
    return Inserted::already_there;
}
