#pragma once
#include <cstddef>
#include <cstdint>
#include <span>

// Part 1. TODO: get this to 32 bytes, and never crossing a cache line.
enum class Side { Buy, Sell };
enum class OrderType { Limit, Market, Stop, Iceberg };

struct Order {
    Side side;
    std::uint64_t id;
    OrderType type;
    std::int64_t price;
    int instrument;
    std::int64_t timestamp;
    long long quantity;
};

// Part 2.
struct Field {
    std::size_t size;
    std::size_t align;
};

struct Layout {
    std::size_t size;
    std::size_t align;
    std::size_t padding;
};

// The layout of a struct with these members, in this order.
constexpr Layout layout_of(std::span<const Field> fields) {
    // TODO
    (void)fields;
    return {};
}

// The smallest size that any order of these members can give.
constexpr std::size_t smallest_size(std::span<const Field> fields) {
    // TODO
    (void)fields;
    return 0;
}
