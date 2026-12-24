#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class SymbolSearch {
public:
    void trade(std::string_view symbol, std::int64_t volume) {
        path_.assign(1, 0);
        for (const char c : symbol) {
            const std::size_t slot = static_cast<std::size_t>(c - 'A');
            if (nodes_[path_.back()].child[slot] == kNone) {
                nodes_[path_.back()].child[slot] = static_cast<std::uint32_t>(nodes_.size());
                nodes_.emplace_back();  // may move the nodes, so hold no references across this
            }
            path_.push_back(nodes_[path_.back()].child[slot]);
        }
        std::uint32_t& id = nodes_[path_.back()].symbol;
        if (id == kNone) {
            id = static_cast<std::uint32_t>(symbols_.size());
            symbols_.push_back({std::string(symbol), 0});
        }
        symbols_[id].volume += volume;
        for (std::size_t k = 1; k < path_.size(); ++k) promote(nodes_[path_[k]].best, id);
    }

    std::vector<std::string> top(std::string_view prefix) const {
        std::uint32_t node = 0;
        for (const char c : prefix) {
            node = nodes_[node].child[static_cast<std::size_t>(c - 'A')];
            if (node == kNone) return {};
        }
        std::vector<std::string> out;
        for (const std::uint32_t id : nodes_[node].best)
            if (id != kNone) out.push_back(symbols_[id].name);
        return out;
    }

private:
    static constexpr std::uint32_t kNone = ~std::uint32_t{0};
    using Best = std::array<std::uint32_t, 3>;  // symbol ids, best first, with kNone in unused places

    struct Symbol { std::string name; std::int64_t volume; };
    struct Node {
        std::array<std::uint32_t, 26> child;
        Best best;
        std::uint32_t symbol = kNone;  // the symbol that ends here, if any
        Node() { child.fill(kNone), best.fill(kNone); }
    };

    bool better(std::uint32_t a, std::uint32_t b) const {
        if (b == kNone) return true;
        const Symbol &x = symbols_[a], &y = symbols_[b];
        return x.volume != y.volume ? x.volume > y.volume : x.name < y.name;
    }

    // Only `id` has changed, and only upwards, so it's the only one that can move.
    void promote(Best& best, std::uint32_t id) const {
        std::size_t i = 0;
        while (i < best.size() && best[i] != id) ++i;
        if (i == best.size()) {
            if (!better(id, best.back())) return;
            best[--i] = id;
        }
        for (; i > 0 && better(id, best[i - 1]); --i) std::swap(best[i], best[i - 1]);
    }

    std::vector<Node> nodes_ = std::vector<Node>(1);  // the root is node 0
    std::vector<Symbol> symbols_;
    std::vector<std::uint32_t> path_;  // kept between calls to avoid allocating
};
