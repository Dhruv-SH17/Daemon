#pragma once
#include <algorithm>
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
    auto add_hole = [&](std::uint64_t first, std::uint64_t last) {  // [first, last)
        while (first < last && out.size() < max_requests) {
            const std::uint64_t count = std::min(last - first, max_count);
            out.push_back({first, count});
            first += count;
        }
    };
    for (std::uint64_t seq : held) {
        if (out.size() == max_requests) return out;
        add_hole(next, seq);
        next = seq + 1;
    }
    add_hole(next, end);  // the messages after the last one held
    return out;
}
