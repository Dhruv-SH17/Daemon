#pragma once
#include <cstddef>
#include <cstdint>
#include <span>

inline std::size_t put_varint(std::span<std::byte> out, std::uint64_t value) {
    (void)out; (void)value;  // TODO
    return 0;
}

inline std::size_t get_varint(std::span<const std::byte> in, std::uint64_t& value) {
    (void)in; (void)value;  // TODO
    return 0;
}

inline std::uint64_t zigzag(std::int64_t x) {
    (void)x;  // TODO
    return 0;
}

inline std::int64_t unzigzag(std::uint64_t x) {
    (void)x;  // TODO
    return 0;
}
