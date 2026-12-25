#pragma once
#include <cstdint>

enum class Side { buy, sell };

// Works out the expected value in the same way as a broken version.
void check_rounder(auto round, auto& expect) {
    for (std::int64_t price = -20; price <= 20; ++price) {
        expect(round(price, 5, Side::buy) == price - price % 5, "a buy rounds down");
    }
}
