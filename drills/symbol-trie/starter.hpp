#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

class SymbolTrie {
public:
    bool insert(std::string_view symbol) {
        (void)symbol;  // TODO
        return false;
    }

    bool contains(std::string_view symbol) const {
        (void)symbol;  // TODO
        return false;
    }

    std::size_t count_prefix(std::string_view prefix) const {
        (void)prefix;  // TODO
        return 0;
    }

    std::string_view longest_match(std::string_view text) const {
        (void)text;  // TODO
        return {};
    }
};
