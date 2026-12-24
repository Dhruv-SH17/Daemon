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
        (void)value;  // TODO
    }

    void put_text(std::string_view text, std::size_t width) {
        (void)text; (void)width;  // TODO
    }

    void begin_message() {}  // TODO
    void end_message() {}    // TODO

    bool ok() const { return ok_; }
    std::size_t size() const { return size_; }

private:
    std::span<std::byte> buffer_;
    std::size_t size_ = 0;
    bool ok_ = true;
};
