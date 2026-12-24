#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

struct Record {
    std::uint64_t time_ns = 0;
    std::uint32_t original_length = 0;
    std::span<const std::byte> data;
};

class PcapReader {
public:
    static std::optional<PcapReader> open(std::span<const std::byte> file) {
        (void)file;  // TODO
        return std::nullopt;
    }

    std::uint32_t link_type() const { return 0; }           // TODO
    std::optional<Record> next() { return std::nullopt; }   // TODO
    bool truncated() const { return false; }                // TODO
};
