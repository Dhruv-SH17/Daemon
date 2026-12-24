#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <string_view>
#include <type_traits>

class WireWriter {
public:
    explicit WireWriter(std::span<std::byte> buffer) : buffer_(buffer) {}

    template <class T>
    void put(T value) {
        static_assert(std::is_integral_v<T> && !std::is_same_v<T, bool>);
        if (std::byte* p = reserve(sizeof(T))) store(p, value);
    }

    void put_text(std::string_view text, std::size_t width) {
        if (text.size() > width) ok_ = false;
        std::byte* p = reserve(width);
        if (!p || width == 0) return;
        std::memset(p, ' ', width);
        if (!text.empty()) std::memcpy(p, text.data(), text.size());
    }

    void begin_message() {
        length_at_ = size_;
        reserve(2);
    }

    void end_message() {
        if (!ok_) return;
        const std::size_t body = size_ - length_at_ - 2;
        if (body > 0xFFFF) {
            ok_ = false;
            return;
        }
        store(buffer_.data() + length_at_, static_cast<std::uint16_t>(body));
    }

    bool ok() const { return ok_; }
    std::size_t size() const { return size_; }

private:
    // Returns where to write n bytes, or nullptr after an error.
    std::byte* reserve(std::size_t n) {
        if (n > buffer_.size() - size_) ok_ = false;  // size_ <= buffer_.size(), so this can't wrap
        if (!ok_) return nullptr;
        std::byte* p = buffer_.data() + size_;
        size_ += n;
        return p;
    }

    template <class T>
    static void store(std::byte* p, T value) {
        const auto u = static_cast<std::uint64_t>(static_cast<std::make_unsigned_t<T>>(value));
        for (std::size_t i = 0; i < sizeof(T); ++i) p[i] = static_cast<std::byte>(u >> (8 * (sizeof(T) - 1 - i)));
    }

    std::span<std::byte> buffer_;
    std::size_t size_ = 0;
    std::size_t length_at_ = 0;
    bool ok_ = true;
};
