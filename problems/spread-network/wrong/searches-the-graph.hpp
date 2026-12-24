#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

class SpreadNetwork {
public:
    explicit SpreadNetwork(std::size_t contracts) : links_(contracts) {}
    bool quote(std::size_t a, std::size_t b, std::int64_t diff) {
        if (const auto known = spread(a, b)) return *known == diff;
        links_[a].emplace_back(b, diff);
        links_[b].emplace_back(a, -diff);
        return true;
    }
    std::optional<std::int64_t> spread(std::size_t a, std::size_t b) {
        std::unordered_map<std::size_t, std::int64_t> seen{{a, 0}};
        std::vector<std::size_t> queue{a};
        for (std::size_t i = 0; i < queue.size(); ++i) {
            const std::size_t x = queue[i];
            if (x == b) return seen[x];
            for (const auto& [y, d] : links_[x])
                if (seen.try_emplace(y, seen[x] + d).second) queue.push_back(y);
        }
        return std::nullopt;
    }

private:
    std::vector<std::vector<std::pair<std::size_t, std::int64_t>>> links_;
};
