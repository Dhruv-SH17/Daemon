#pragma once
#include <cstdint>

constexpr std::int32_t pick(bool take_a, std::int32_t a, std::int32_t b) {
    const std::int32_t mask = -static_cast<std::int32_t>(take_a);  // all ones, or 0
    return (a & mask) | (b & ~mask);
}

constexpr std::int32_t smaller(std::int32_t a, std::int32_t b) { return b + ((a - b) & ((a - b) >> 31)); }
constexpr std::int32_t larger(std::int32_t a, std::int32_t b) { return pick(a < b, b, a); }

constexpr std::uint32_t magnitude(std::int32_t x) {
    const std::uint32_t mask = -static_cast<std::uint32_t>(x < 0);
    return (static_cast<std::uint32_t>(x) ^ mask) - mask;  // flips the bits and adds 1, if negative
}

constexpr int sign(std::int32_t x) { return static_cast<int>(x > 0) - static_cast<int>(x < 0); }
