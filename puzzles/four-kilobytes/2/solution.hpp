#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

// The buffer is always full of blocks, one after another. Each starts with a header, and its length includes the header.
class Memory {
public:
    Memory() { write(0, {capacity, false}); }
    Memory(const Memory&) = delete;
    Memory& operator=(const Memory&) = delete;

    void* allocate(std::size_t size) {
        if (size > capacity - header_size) return nullptr;
        const auto need = static_cast<std::uint32_t>((size + 15) / 16 * 16 + header_size);
        for (std::uint32_t at = 0; at < capacity;) {
            Header block = read(at);
            if (!block.used) {
                // Take in every free block that follows, so that neighbours become one.
                while (at + block.length < capacity) {
                    const Header next = read(at + block.length);
                    if (next.used) break;
                    block.length += next.length;
                }
                if (block.length >= need) {
                    if (block.length > need) write(at + need, {block.length - need, false});
                    write(at, {need, true});
                    return buffer_ + at + header_size;
                }
                write(at, block);
            }
            at += block.length;
        }
        return nullptr;
    }

    void release(void* p) {
        if (!p) return;
        const auto at = static_cast<std::uint32_t>(static_cast<unsigned char*>(p) - buffer_ - header_size);
        Header block = read(at);
        block.used = false;
        write(at, block);
    }

private:
    struct Header {
        std::uint32_t length;
        bool used;
    };
    static constexpr std::uint32_t capacity = 4096;
    static constexpr std::uint32_t header_size = 16;  // more than it needs, to keep the caller's bytes on a multiple of 16
    static_assert(sizeof(Header) <= header_size);

    Header read(std::uint32_t at) const {
        Header h;
        std::memcpy(&h, buffer_ + at, sizeof h);
        return h;
    }
    void write(std::uint32_t at, Header h) { std::memcpy(buffer_ + at, &h, sizeof h); }

    alignas(16) unsigned char buffer_[capacity];
};
