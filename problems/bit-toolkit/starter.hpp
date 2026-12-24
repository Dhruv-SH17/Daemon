#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>

constexpr bool is_pow2(std::uint64_t x) noexcept {
    // TODO
    (void)x;
    return false;
}

// align is a power of two.
constexpr std::uint64_t align_up(std::uint64_t x, std::uint64_t align) noexcept {
    // TODO
    (void)align;
    return x;
}

// Returns 0 if the answer doesn't fit.
constexpr std::uint64_t next_pow2(std::uint64_t x) noexcept {
    // TODO
    return x;
}

// Calls f(position) for each set bit, lowest first.
template <class F>
constexpr void for_each_set_bit(std::uint64_t bits, F&& f) {
    // TODO
    (void)bits;
    (void)f;
}

template <std::size_t N>
class LevelBitmap {
    static_assert(N >= 1);

public:
    constexpr void set(std::size_t level) noexcept {
        // TODO
        (void)level;
    }

    constexpr void clear(std::size_t level) noexcept {
        // TODO
        (void)level;
    }

    constexpr bool test(std::size_t level) const noexcept {
        // TODO
        (void)level;
        return false;
    }

    // The lowest set level >= from, or N.
    constexpr std::size_t find_next(std::size_t from) const noexcept {
        // TODO
        (void)from;
        return N;
    }

    // The highest set level <= from, or N.
    constexpr std::size_t find_prev(std::size_t from) const noexcept {
        // TODO
        (void)from;
        return N;
    }

private:
    // TODO: storage
};
