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
    (void)next, (void)end, (void)held, (void)max_count, (void)max_requests;  // TODO
    return {};
}
