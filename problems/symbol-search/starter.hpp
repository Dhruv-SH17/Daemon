#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

class SymbolSearch {
public:
    void trade(std::string_view symbol, std::int64_t volume) {
        (void)symbol, (void)volume;  // TODO
    }

    std::vector<std::string> top(std::string_view prefix) const {
        (void)prefix;  // TODO
        return {};
    }
};
