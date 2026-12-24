#pragma once
#include <algorithm>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class MiniLsm {
public:
    explicit MiniLsm(std::size_t memtable_limit) : limit_(memtable_limit) {}

    void put(const std::string& key, const std::string& value) { write(key, value); }
    void erase(const std::string& key) { write(key, std::nullopt); }

    std::optional<std::string> get(const std::string& key) const {
        if (auto it = memtable_.find(key); it != memtable_.end()) return it->second;
        for (auto run = runs_.rbegin(); run != runs_.rend(); ++run) {  // newest first
            auto it = std::lower_bound(run->begin(), run->end(), key,
                                       [](const auto& entry, const std::string& k) { return entry.first < k; });
            if (it != run->end() && it->first == key && it->second) return it->second;  // a tombstone ends the search too
        }
        return std::nullopt;
    }

    void compact() {
        Table merged;
        for (Run& run : runs_) {  // oldest first, so newer entries overwrite older ones
            for (auto& [key, value] : run) merged[key] = std::move(value);
        }
        // Every run took part, so no older value can reappear once the tombstones go.
        std::erase_if(merged, [](const auto& entry) { return !entry.second; });
        runs_.clear();
        if (!merged.empty()) runs_.emplace_back(merged.begin(), merged.end());
    }

    std::size_t run_count() const { return runs_.size(); }
    std::size_t run_entries() const {
        std::size_t n = 0;
        for (const Run& run : runs_) n += run.size();
        return n;
    }

private:
    using Value = std::optional<std::string>;  // empty: a tombstone
    using Table = std::map<std::string, Value>;
    using Run = std::vector<std::pair<std::string, Value>>;  // sorted by key

    void write(const std::string& key, Value value) {
        memtable_[key] = std::move(value);
        if (memtable_.size() < limit_) return;
        runs_.emplace_back(memtable_.begin(), memtable_.end());
        memtable_.clear();
    }

    std::size_t limit_;
    Table memtable_;
    std::vector<Run> runs_;  // oldest first
};
