#pragma once
#include <algorithm>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

class SymbolSearch {
public:
    void trade(std::string_view symbol, std::int64_t volume) { volume_[std::string(symbol)] += volume; }
    std::vector<std::string> top(std::string_view prefix) const {
        std::vector<std::pair<std::int64_t, std::string>> all;
        for (auto it = volume_.lower_bound(std::string(prefix)); it != volume_.end() && it->first.starts_with(prefix); ++it) {
            all.emplace_back(-it->second, it->first);
            std::sort(all.begin(), all.end());
            if (all.size() > 3) all.pop_back();
        }
        std::vector<std::string> out;
        for (auto& [v, name] : all) out.push_back(name);
        return out;
    }

private:
    std::map<std::string, std::int64_t> volume_;
};
