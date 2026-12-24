#pragma once
#include <cstdint>
#include <vector>

struct Msg {
    std::int64_t ts;
    int id;
    bool operator==(const Msg&) const = default;
};

inline std::vector<Msg> merge_feeds(const std::vector<std::vector<Msg>>& feeds) {
    std::vector<std::size_t> pos(feeds.size(), 0);
    std::vector<Msg> out;
    for (;;) {
        std::size_t best = feeds.size();
        for (std::size_t f = 0; f < feeds.size(); ++f)
            if (pos[f] < feeds[f].size() && (best == feeds.size() || feeds[f][pos[f]].ts < feeds[best][pos[best]].ts)) best = f;
        if (best == feeds.size()) return out;
        out.push_back(feeds[best][pos[best]++]);
    }
}
