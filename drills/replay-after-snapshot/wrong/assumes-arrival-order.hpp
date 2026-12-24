#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

struct Update { std::uint64_t seq; int value; };

inline std::optional<std::vector<Update>> replay(std::uint64_t snapshot_seq, std::vector<Update> buffered) {

    std::vector<Update> out;
    std::uint64_t next = snapshot_seq + 1;
    for (const Update& u : buffered) {
        if (u.seq < next) continue;  // already in the snapshot, or a duplicate
        if (u.seq > next) return std::nullopt;
        out.push_back(u);
        ++next;
    }
    return out;
}
