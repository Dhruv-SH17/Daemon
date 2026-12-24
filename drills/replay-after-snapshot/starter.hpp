#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

struct Update { std::uint64_t seq; int value; };

inline std::optional<std::vector<Update>> replay(std::uint64_t snapshot_seq, std::vector<Update> buffered) {
    (void)snapshot_seq;  // TODO
    return buffered;
}
