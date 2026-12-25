#pragma once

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

void check_fee(auto fee, auto& expect) {
    for (int qty = 0; qty <= 10'000; qty += 50)
        for (int price : {0, 1, 100, 1000, 10'000})
            for (char venue : {'X', 'D', 'N'})
                for (bool maker : {false, true})
                    expect(fee(qty, price, venue, maker) >= 0, "a fee is never negative");
}
