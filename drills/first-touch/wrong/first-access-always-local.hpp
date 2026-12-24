#pragma once
#include <cstddef>
#include <cstdint>
#include <new>
#include <optional>
#include <unordered_map>
#include <vector>

class FirstTouch {
public:
    FirstTouch(int nodes, std::size_t pages_per_node) : free_(static_cast<std::size_t>(nodes), pages_per_node) {}

    bool access(int node, std::uint64_t address) {
        const std::uint64_t page = address / kPage;
        auto it = home_.find(page);
        if (it == home_.end()) {
            home_.emplace(page, place(node));
            return true;
        }
        const bool local = it->second == node;
        remote_ += !local;
        return local;
    }

    std::optional<int> home(std::uint64_t address) const {
        const auto it = home_.find(address / kPage);
        if (it == home_.end()) return std::nullopt;
        return it->second;
    }

    std::size_t remote_accesses() const { return remote_; }

private:
    static constexpr std::uint64_t kPage = 4096;

    int place(int preferred) {
        for (std::size_t i = 0; i < free_.size(); ++i) {
            const std::size_t node = (static_cast<std::size_t>(preferred) + i) % free_.size();
            if (free_[node] == 0) continue;
            --free_[node];
            return static_cast<int>(node);
        }
        throw std::bad_alloc{};
    }

    std::vector<std::size_t> free_;               // free pages on each node
    std::unordered_map<std::uint64_t, int> home_;  // page number to node
    std::size_t remote_ = 0;
};
