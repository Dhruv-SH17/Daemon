#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

class ByteReader {
public:
    explicit ByteReader(std::span<const std::byte> data) noexcept {
        // TODO
        (void)data;
    }

    // Reads a big-endian integer of sizeof(T) bytes.
    template <class T>
    bool read(T& out) noexcept {
        // TODO
        (void)out;
        return false;
    }

    // Reads a big-endian integer of 6 bytes.
    bool read_u48(std::uint64_t& out) noexcept {
        // TODO
        (void)out;
        return false;
    }

    // Reads n characters and removes trailing spaces.
    bool read_text(std::size_t n, std::string_view& out) noexcept {
        // TODO
        (void)n;
        (void)out;
        return false;
    }

    bool skip(std::size_t n) noexcept {
        // TODO
        (void)n;
        return false;
    }

    std::size_t remaining() const noexcept {
        // TODO
        return 0;
    }

private:
    // TODO: state
};
