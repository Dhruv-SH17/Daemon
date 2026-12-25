#pragma once
#include <cstdint>

enum class Side { buy, sell };

// round(price, tick, side) calls the version being tested.
void check_rounder(auto round, auto& expect) {
    expect(round(103, 5, Side::buy) == 100, "a buy rounds down");
    // TODO: add checks until every broken version is caught
}
