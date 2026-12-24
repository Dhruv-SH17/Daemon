#pragma once
#include <algorithm>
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
        if (file.size() < file_header) return std::nullopt;
        for (bool big_endian : {false, true}) {
            const std::uint32_t magic = read32(file, 0, big_endian);
            if (magic == 0xa1b2c3d4 || magic == 0xa1b23c4d)
                return PcapReader(file, big_endian, magic == 0xa1b23c4d ? 1 : 1000);
        }
        return std::nullopt;
    }

    std::uint32_t link_type() const { return link_type_; }
    bool truncated() const { return truncated_; }

    std::optional<Record> next() {
        if (rest_.empty() || truncated_) return std::nullopt;
        if (rest_.size() < record_header) return stop();
        auto field = [&](std::size_t i) { return read32(rest_, i * 4, big_endian_); };
        const std::uint32_t captured = field(2);
        if (captured > rest_.size() - record_header) return stop();

        Record r;
        r.time_ns = std::uint64_t{field(0)} * 1'000'000'000 + std::uint64_t{field(1)} * ns_per_unit_;
        r.original_length = field(3);
        r.data = rest_.subspan(record_header, captured);
        rest_ = rest_.subspan(std::min<std::size_t>(rest_.size(), record_header + r.original_length));
        return r;
    }

private:
    static constexpr std::size_t file_header = 24, record_header = 16;

    PcapReader(std::span<const std::byte> file, bool big_endian, std::uint32_t ns_per_unit)
        : rest_(file.subspan(file_header)), big_endian_(big_endian), ns_per_unit_(ns_per_unit),
          link_type_(read32(file, 20, big_endian)) {}

    static std::uint32_t read32(std::span<const std::byte> s, std::size_t at, bool big_endian) {
        std::uint32_t v = 0;
        for (std::size_t i = 0; i < 4; ++i)
            v = v << 8 | std::to_integer<std::uint32_t>(s[big_endian ? at + i : at + 3 - i]);
        return v;
    }
    std::optional<Record> stop() {
        truncated_ = true;
        return std::nullopt;
    }

    std::span<const std::byte> rest_;
    bool big_endian_;
    std::uint32_t ns_per_unit_;
    std::uint32_t link_type_;
    bool truncated_ = false;
};
