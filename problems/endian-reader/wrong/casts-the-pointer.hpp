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
        if (sizeof(T) > data_.size()) return false;
        const T raw = *reinterpret_cast<const T*>(data_.data());
        if constexpr (sizeof(T) == 1) out = raw;
        else if constexpr (sizeof(T) == 2) out = static_cast<T>(__builtin_bswap16(static_cast<std::uint16_t>(raw)));
        else if constexpr (sizeof(T) == 4) out = static_cast<T>(__builtin_bswap32(static_cast<std::uint32_t>(raw)));
        else out = static_cast<T>(__builtin_bswap64(static_cast<std::uint64_t>(raw)));
        data_ = data_.subspan(sizeof(T));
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
        for (std::size_t i = 0; i < N; ++i) v = (v << 8) | std::to_integer<std::uint64_t>(data_[i]);
        out = v;
        data_ = data_.subspan(N);
        return true;
    }

    std::span<const std::byte> data_;  // what's left to read
};
