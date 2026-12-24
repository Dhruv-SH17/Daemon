#pragma once
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>

using Variables = std::unordered_map<std::string, std::int64_t>;

class Formula {
public:
    explicit Formula(std::string_view text) { (void)text; }  // TODO

    std::int64_t evaluate(const Variables& vars) const {
        (void)vars;  // TODO
        return 0;
    }
};
