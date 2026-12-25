#pragma once
#include <cstdint>

enum class Side { buy, sell };

void check_rounder(auto round, auto& expect) {
    expect(round(103, 5, Side::buy) == 100, "a buy rounds down");
    expect(round(103, 5, Side::sell) == 105, "a sell rounds up");
    expect(round(104, 5, Side::buy) == 100, "just below a tick");
    expect(round(100, 5, Side::sell) == 100, "on a tick");
    expect(round(999'999'999'999, 1'000'000, Side::buy) == 999'999'000'000, "large");
}
