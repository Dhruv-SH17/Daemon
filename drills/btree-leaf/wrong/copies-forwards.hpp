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
    std::size_t n = 0;
    for (std::size_t i = 0; i < leaf.count; ++i) n += leaf.keys[i] < key;  // no branch on the data
    return n;
}

template <std::size_t N>
void insert_with_room(Leaf<N>& leaf, std::int64_t key) {
    const auto at = leaf.keys.begin() + static_cast<std::ptrdiff_t>(count_less(leaf, key));
    const auto end = leaf.keys.begin() + static_cast<std::ptrdiff_t>(leaf.count);
    for (auto it = at; it != end; ++it) *(it + 1) = *it;
    *at = key;
    ++leaf.count;
}

enum class Inserted { yes, already_there, split };

template <std::size_t N>
Inserted insert(Leaf<N>& leaf, std::int64_t key, Leaf<N>& right) {
    const std::size_t at = count_less(leaf, key);
    if (at < leaf.count && leaf.keys[at] == key) return Inserted::already_there;
    if (leaf.count < N) {
        insert_with_room(leaf, key);
        return Inserted::yes;
    }
    std::copy(leaf.keys.begin() + N / 2, leaf.keys.end(), right.keys.begin());
    leaf.count = N / 2;
    right.count = N - N / 2;
    insert_with_room(key > right.keys[0] ? right : leaf, key);
    return Inserted::split;
}
