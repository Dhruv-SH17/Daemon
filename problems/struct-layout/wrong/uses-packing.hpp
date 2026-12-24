#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>

enum class Side : std::uint8_t { Buy, Sell };
enum class OrderType : std::uint8_t { Limit, Market, Stop, Iceberg };

struct __attribute__((packed, aligned(32))) Order {
    std::uint64_t id;
    std::int64_t price;
    std::int64_t timestamp;
    std::uint32_t quantity;    // int32_t would stop at about 2.1 billion
    std::uint16_t instrument;  // int16_t would stop at 32,767
    Side side;
    OrderType type;
};

struct Field {
    std::size_t size;
    std::size_t align;
};

struct Layout {
    std::size_t size;
    std::size_t align;
    std::size_t padding;
};

constexpr std::size_t round_up(std::size_t n, std::size_t align) {
    return (n + align - 1) & ~(align - 1);
}

constexpr Layout layout_of(std::span<const Field> fields) {
    std::size_t offset = 0, align = 1, used = 0;
    for (const Field& f : fields) {
        offset = round_up(offset, f.align) + f.size;
        align = std::max(align, f.align);
        used += f.size;
    }
    const std::size_t size = round_up(offset, align);  // so that array elements stay aligned
    return {size, align, size - used};
}

// In descending order of alignment there are no gaps between members, so only the end needs padding.
constexpr std::size_t smallest_size(std::span<const Field> fields) {
    std::size_t align = 1, used = 0;
    for (const Field& f : fields) {
        align = std::max(align, f.align);
        used += f.size;
    }
    return round_up(used, align);
}
