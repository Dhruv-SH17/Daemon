#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <queue>
#include <tuple>
#include <vector>

struct Msg {
    std::int64_t ts;
    int id;
    bool operator==(const Msg&) const = default;
};

inline std::vector<Msg> merge_feeds(const std::vector<std::vector<Msg>>& feeds) {
    using Next = std::tuple<std::int64_t, std::size_t, std::size_t>;  // timestamp, feed, position
    const auto later = [](const Next& a, const Next& b) { return std::get<0>(a) != std::get<0>(b) ? std::get<0>(a) > std::get<0>(b) : std::get<1>(a) < std::get<1>(b); };
    std::priority_queue<Next, std::vector<Next>, decltype(later)> heap(later);
    std::size_t total = 0;
    for (std::size_t f = 0; f < feeds.size(); ++f) {
        total += feeds[f].size();
        if (!feeds[f].empty()) heap.emplace(feeds[f][0].ts, f, 0);
    }
    std::vector<Msg> out;
    out.reserve(total);
    while (!heap.empty()) {
        const auto [ts, f, i] = heap.top();
        heap.pop();
        out.push_back(feeds[f][i]);
        if (i + 1 < feeds[f].size()) heap.emplace(feeds[f][i + 1].ts, f, i + 1);
    }
    return out;
}
