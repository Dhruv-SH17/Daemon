#pragma once
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

struct Stretch {
    std::size_t first;
    std::size_t length;
    bool operator==(const Stretch&) const = default;
};

inline Stretch cover(const std::vector<std::string>& tape, const std::vector<std::string>& basket) {
    std::unordered_map<std::string, int> need;  // copies still needed; negative means spare
    for (const auto& s : basket) ++need[s];
    std::size_t missing = basket.size(), left = 0;
    Stretch best{0, 0};
    for (std::size_t right = 0; right < tape.size(); ++right) {
        if (auto it = need.find(tape[right]); it != need.end()) --it->second;
        const auto count = [&] {
            std::size_t n = 0;
            for (const auto& [s, c] : need) n += c > 0;
            return n;
        };
        missing = count();
        while (missing == 0) {
            const std::size_t length = right + 1 - left;
            if (best.length == 0 || length < best.length) best = {left, length};
            if (auto it = need.find(tape[left]); it != need.end()) ++it->second;
            ++left;
            missing = count();
        }
    }
    return best;
}
