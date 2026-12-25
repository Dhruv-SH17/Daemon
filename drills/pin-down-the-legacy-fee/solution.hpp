#pragma once
#include <string>

// Don't change this. It's what clients are billed with.
inline int legacy_fee(int qty, int price, char venue, bool maker) {
    int f = 0;
    if (qty > 0) {
        f = qty * price / 1000;
        if (venue == 'X') {
            if (qty >= 500) f = f / 2;
            else f = f + 3;
        } else if (venue == 'D') {
            f = maker ? 0 : f * 2;
        }
        if (maker && venue != 'D') f = f - qty / 100;
        if (f < 1 && !maker) f = 1;
        if (f > 5000) f = 5000;
    }
    return f;
}

// fee(qty, price, venue, maker) calls the rewrite being tested.
void check_fee(auto fee, auto& expect) {
    // Every number that the old code compares with, its neighbours, and some ordinary values.
    const int quantities[] = {-10'000, -500, -1, 0, 1, 2, 50, 99, 100, 101, 250, 499, 500, 501, 999, 1000, 5000, 9999, 10'000};
    const int prices[] = {0, 1, 2, 9, 10, 11, 50, 99, 100, 101, 499, 500, 501, 999, 1000, 1001, 5000, 9999, 10'000};
    const char venues[] = {'X', 'D', 'N', 'x', 'd', ' ', '\0'};
    for (int qty : quantities)
        for (int price : prices)
            for (char venue : venues)
                for (bool maker : {false, true})
                    if (fee(qty, price, venue, maker) != legacy_fee(qty, price, venue, maker))
                        expect(false, "qty " + std::to_string(qty) + ", price " + std::to_string(price) + ", venue " + venue + (maker ? ", maker" : ", taker"));
}
