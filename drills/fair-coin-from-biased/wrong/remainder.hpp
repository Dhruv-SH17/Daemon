#pragma once
template <class Flip>
bool fair_flip(Flip&& biased) {
    for (;;) {
        const bool first = biased();
        const bool second = biased();
        if (first != second) return first;  // p(1 - p) either way round
    }
}

template <class Flip>
int fair_roll(Flip&& fair, int sides) {
    for (;;) {
        // Build a uniform number below a power of two, one bit at a time.
        long long range = 1, value = 0;
        while (range < sides) {
            range *= 2;
            value = value * 2 + (fair() ? 1 : 0);
        }
        return static_cast<int>(value % sides) + 1;
    }
}
