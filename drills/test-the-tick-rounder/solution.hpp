#pragma once
#include <cstdint>

enum class Side { buy, sell };

// round(price, tick, side) calls the version being tested.
void check_rounder(auto round, auto& expect) {
    struct Case {
        std::int64_t price, tick, buy, sell;
        const char* what;
    };
    const Case cases[] = {
        {103, 5, 100, 105, "between two ticks"},
        {101, 5, 100, 105, "just above a tick"},
        {104, 5, 100, 105, "just below a tick"},
        {100, 5, 100, 100, "already on a tick"},
        {0, 5, 0, 0, "zero"},
        {3, 5, 0, 5, "between zero and the first tick"},
        {-3, 5, -5, 0, "a negative price near zero"},
        {-103, 5, -105, -100, "a negative price"},
        {-100, 5, -100, -100, "a negative price on a tick"},
        {7, 1, 7, 7, "a tick of 1"},
        {999'999'999'999, 1'000'000, 999'999'000'000, 1'000'000'000'000, "a price too big for 32 bits"},
    };
    for (const Case& c : cases) {
        expect(round(c.price, c.tick, Side::buy) == c.buy, c.what);
        expect(round(c.price, c.tick, Side::sell) == c.sell, c.what);
    }
}
