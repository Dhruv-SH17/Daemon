#pragma once
#include <cmath>
#include <cstdint>

// Always ends flat, and only looks at the profit.
template <class Keeper>
void check_position_keeper(auto& expect) {
    Keeper a;
    a.fill(100, 50), a.fill(100, 60), a.fill(-150, 70), a.fill(-50, 80);
    expect(std::abs(a.realised() - 3500) < 0.01, "a long round trip");
    Keeper b;
    b.fill(-100, 50), b.fill(150, 40), b.fill(-50, 45);
    expect(std::abs(b.realised() - 1250) < 0.01, "through zero and back");
}
