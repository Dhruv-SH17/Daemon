#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

// The free list from before, with a table of handles in front of it. The gaps are still stuck.
class Memory {
public:
    using Handle = std::uint64_t;

    Memory() { write(0, {capacity, false}); }
    Memory(const Memory&) = delete;
    Memory& operator=(const Memory&) = delete;

    Handle allocate(std::size_t size) {
        for (std::size_t i = 0; i < slots_.size(); ++i) {
            if (slots_[i].held) continue;
            const std::uint32_t at = find_space(size);
            if (at == capacity) return 0;
            slots_[i] = {at + header_size, slots_[i].generation + 1, true};
            return Handle{slots_[i].generation} << 32 | i;
        }
        return 0;
    }

    void* get(Handle h) { return valid(h) ? buffer_ + slots_[h & 0xffffffff].at : nullptr; }

    bool release(Handle h) {
        if (!valid(h)) return false;
        Slot& slot = slots_[h & 0xffffffff];
        Header block = read(slot.at - header_size);
        block.used = false;
        write(slot.at - header_size, block);
        slot.held = false;
        return true;
    }

private:
    struct Header { std::uint32_t length; bool used; };
    struct Slot { std::uint32_t at = 0, generation = 0; bool held = false; };
    static constexpr std::uint32_t capacity = 4096, header_size = 16;

    bool valid(Handle h) const {
        const auto i = h & 0xffffffff;
        return i < slots_.size() && slots_[i].held && slots_[i].generation == h >> 32;
    }

    std::uint32_t find_space(std::size_t size) {
        if (size > capacity - header_size) return capacity;
        const auto need = static_cast<std::uint32_t>((size + 15) / 16 * 16 + header_size);
        for (std::uint32_t at = 0; at < capacity;) {
            Header block = read(at);
            if (!block.used) {
                while (at + block.length < capacity) {
                    const Header next = read(at + block.length);
                    if (next.used) break;
                    block.length += next.length;
                }
                if (block.length >= need) {
                    if (block.length > need) write(at + need, {block.length - need, false});
                    write(at, {need, true});
                    return at;
                }
                write(at, block);
            }
            at += block.length;
        }
        return capacity;
    }

    Header read(std::uint32_t at) const {
        Header h;
        std::memcpy(&h, buffer_ + at, sizeof h);
        return h;
    }
    void write(std::uint32_t at, Header h) { std::memcpy(buffer_ + at, &h, sizeof h); }

    alignas(16) unsigned char buffer_[capacity];
    std::array<Slot, 128> slots_{};
};
