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

// Little-endian matches x86-64, so there's nothing to swap. memcpy makes any address safe.
template <class T>
T load(const std::byte* p) {
    T v;
    std::memcpy(&v, p, sizeof v);
    return v;
}

inline Decoded decode(std::span<const std::byte> in) {
    constexpr std::size_t kHeader = 8, kTradeV0 = 12;
    if (in.size() < kHeader) return {Status::need_more, 0, {}};
    const std::size_t length = load<std::uint16_t>(in.data());
    const std::size_t total = kHeader + length;
    if (in.size() < total) return {Status::need_more, 0, {}};
    if (load<std::uint16_t>(in.data() + 2) != 7) return {Status::other, total, {}};
    if (length < kTradeV0) return {Status::bad, 0, {}};

    // Copies the field at this offset, if the body is long enough to hold it.
    const std::byte* const body = in.data() + kHeader;
    const auto read = [&](std::size_t offset, auto& field) {
        if (offset < length || offset + sizeof field <= in.size() - kHeader) std::memcpy(&field, body + offset, sizeof field);
    };
    Trade t;
    read(0, t.price);
    read(8, t.qty);
    read(12, t.aggressor);
    read(13, t.match_id);
    return {Status::trade, total, t};
}
