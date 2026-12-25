#pragma once
#include <cmath>
#include <cstdint>

// Keeper has fill(qty, price), position(), average_price() and realised().
template <class Keeper>
void check_position_keeper(auto& expect) {
    Keeper k;
    k.fill(100, 50);
    k.fill(-40, 53);
    expect(k.position() == 60, "part of a long is sold");
    expect(std::abs(k.realised() - 120) < 0.01, "40 units made 3 each");
    // TODO: add checks until every broken version is caught
}
