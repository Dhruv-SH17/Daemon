#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

struct Update { std::uint64_t seq; int value; };

inline std::optional<std::vector<Update>> replay(std::uint64_t snapshot_seq, std::vector<Update> buffered) {
    std::sort(buffered.begin(), buffered.end(), [](const Update& a, const Update& b) { return a.seq < b.seq; });
    std::vector<Update> out;
    std::uint64_t next = snapshot_seq;
    for (const Update& u : buffered) {
        if (u.seq < next) continue;  // already in the snapshot, or a duplicate
        if (u.seq > std::max(next, snapshot_seq + 1)) return std::nullopt;
        next = u.seq;
        out.push_back(u);
        ++next;
    }
    return out;
}
