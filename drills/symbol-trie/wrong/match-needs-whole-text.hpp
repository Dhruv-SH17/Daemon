#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

class SymbolTrie {
public:
    bool insert(std::string_view symbol) {
        if (contains(symbol)) return false;  // so that the counts below are only raised once
        std::uint32_t at = 0;
        ++nodes_[0].count;
        for (char c : symbol) {
            std::uint32_t next = nodes_[at].child[slot(c)];
            if (next == 0) {
                next = static_cast<std::uint32_t>(nodes_.size());
                nodes_.emplace_back();  // may move every node, so hold indices and not references
                nodes_[at].child[slot(c)] = next;
            }
            at = next;
            ++nodes_[at].count;
        }
        nodes_[at].is_symbol = true;
        return true;
    }

    bool contains(std::string_view symbol) const {
        const Node* n = walk(symbol);
        return n && n->is_symbol;
    }

    std::size_t count_prefix(std::string_view prefix) const {
        const Node* n = walk(prefix);
        return n ? n->count : 0;
    }

    std::string_view longest_match(std::string_view text) const {
        std::uint32_t at = 0;
        std::size_t best = 0;
        for (std::size_t i = 0; i < text.size(); ++i) {
            at = nodes_[at].child[slot(text[i])];
            if (at == 0) return {};
            if (nodes_[at].is_symbol) best = i + 1;
        }
        return text.substr(0, best);
    }

private:
    struct Node {
        std::array<std::uint32_t, 26> child{};  // 0 means none: the root is nobody's child
        std::uint32_t count = 0;                // symbols that pass through or end here
        bool is_symbol = false;
    };

    static std::size_t slot(char c) { return static_cast<std::size_t>(c - 'A'); }

    const Node* walk(std::string_view s) const {
        std::uint32_t at = 0;
        for (char c : s) {
            at = nodes_[at].child[slot(c)];
            if (at == 0) return nullptr;
        }
        return &nodes_[at];
    }

    std::vector<Node> nodes_ = std::vector<Node>(1);
};
