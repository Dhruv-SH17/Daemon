#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

struct Request {
    std::uint64_t first;
    std::uint64_t count;
};

inline std::vector<Request> build_requests(std::uint64_t next, std::uint64_t end, std::span<const std::uint64_t> held,
                                           std::uint64_t max_count, std::size_t max_requests) {
    std::vector<Request> out;
    std::size_t h = 0;
    for (std::uint64_t seq = next; seq < end; ++seq) {
        if (h < held.size() && held[h] == seq) { ++h; continue; }
        if (!out.empty() && out.back().first + out.back().count == seq && out.back().count < max_count) ++out.back().count;
        else if (out.size() < max_requests) out.push_back({seq, 1});
    }
    return out;
}
