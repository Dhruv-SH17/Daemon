#pragma once
#include <cstdint>
#include <vector>

struct Msg {
    std::int64_t ts;
    int id;
    bool operator==(const Msg&) const = default;
};

inline std::vector<Msg> merge_feeds(const std::vector<std::vector<Msg>>& feeds) {
    (void)feeds;  // TODO
    return {};
}
