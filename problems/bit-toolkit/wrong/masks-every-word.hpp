#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>

constexpr bool is_pow2(std::uint64_t x) noexcept { return x != 0 && (x & (x - 1)) == 0; }

constexpr std::uint64_t align_up(std::uint64_t x, std::uint64_t align) noexcept {
    return (x + align - 1) & ~(align - 1);
}

constexpr std::uint64_t next_pow2(std::uint64_t x) noexcept {
    if (x <= 1) return 1;
    const auto shift = std::bit_width(x - 1);
    return shift == 64 ? 0 : std::uint64_t{1} << shift;  // a shift by 64 would be undefined
}

template <class F>
constexpr void for_each_set_bit(std::uint64_t bits, F&& f) {
    for (; bits != 0; bits &= bits - 1) f(std::countr_zero(bits));  // one step per set bit
}

template <std::size_t N>
class LevelBitmap {
    static_assert(N >= 1);

public:
    constexpr void set(std::size_t level) noexcept { words_[level / 64] |= bit(level); }
    constexpr void clear(std::size_t level) noexcept { words_[level / 64] &= ~bit(level); }
    constexpr bool test(std::size_t level) const noexcept { return (words_[level / 64] & bit(level)) != 0; }

    constexpr std::size_t find_next(std::size_t from) const noexcept {
        if (from >= N) return N;
        std::size_t w = from / 64;
        std::uint64_t bits = words_[w] & (~std::uint64_t{0} << (from % 64));  // drop the levels below from
        while (bits == 0) {
            if (++w == words_.size()) return N;
            bits = words_[w] & (~std::uint64_t{0} << (from % 64));
        }
        return w * 64 + static_cast<std::size_t>(std::countr_zero(bits));
    }

    constexpr std::size_t find_prev(std::size_t from) const noexcept {
        from = std::min(from, N - 1);
        std::size_t w = from / 64;
        std::uint64_t bits = words_[w] & (~std::uint64_t{0} >> (63 - from % 64));  // drop the levels above from
        while (bits == 0) {
            if (w == 0) return N;
            bits = words_[--w];
        }
        return w * 64 + 63 - static_cast<std::size_t>(std::countl_zero(bits));
    }

private:
    static constexpr std::uint64_t bit(std::size_t level) noexcept { return std::uint64_t{1} << (level % 64); }

    std::array<std::uint64_t, (N + 63) / 64> words_{};
};
