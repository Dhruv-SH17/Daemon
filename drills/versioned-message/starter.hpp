#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>

struct Trade {
    std::int64_t price = 0;
    std::uint32_t qty = 0;
    char aggressor = '?';        // '?' if the message has no such field
    std::uint64_t match_id = 0;  // 0 if the message has no such field
};

enum class Status { trade, other, need_more, bad };
struct Decoded { Status status; std::size_t consumed; Trade trade; };

inline Decoded decode(std::span<const std::byte> in) {
    (void)in;  // TODO
    return {Status::bad, 0, {}};
}
