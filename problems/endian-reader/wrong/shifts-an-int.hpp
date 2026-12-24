#pragma once
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

class ByteReader {
public:
    explicit ByteReader(std::span<const std::byte> data) noexcept : data_(data) {}

    template <std::integral T>
    bool read(T& out) noexcept {
        std::uint64_t v = 0;
        if (!read_be<sizeof(T)>(v)) return false;
        out = static_cast<T>(v);  // modulo 2^N since C++20, so negative values come out right
        return true;
    }

    bool read_u48(std::uint64_t& out) noexcept { return read_be<6>(out); }

    bool read_text(std::size_t n, std::string_view& out) noexcept {
        if (n > data_.size()) return false;
        // A char pointer may look at any object, so this cast is allowed.
        std::string_view text(reinterpret_cast<const char*>(data_.data()), n);
        while (text.ends_with(' ')) text.remove_suffix(1);
        out = text;
        data_ = data_.subspan(n);
        return true;
    }

    bool skip(std::size_t n) noexcept {
        if (n > data_.size()) return false;
        data_ = data_.subspan(n);
        return true;
    }

    std::size_t remaining() const noexcept { return data_.size(); }

private:
    // Works byte by byte, so neither alignment nor the machine's own byte order matters.
    template <std::size_t N>
    bool read_be(std::uint64_t& out) noexcept {
        if (N > data_.size()) return false;
        std::uint64_t v = 0;
        for (std::size_t i = 0; i < N; ++i) {
            const int byte = std::to_integer<int>(data_[i]);
            v += static_cast<std::uint64_t>(byte << (8 * ((N - 1 - i) % 4))) << ((N - 1 - i) / 4 * 32);
        }
        out = v;
        data_ = data_.subspan(N);
        return true;
    }

    std::span<const std::byte> data_;  // what's left to read
};
