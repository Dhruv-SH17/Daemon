#pragma once
template <class Flip>
bool fair_flip(Flip&& biased) {
    return biased();  // TODO
}

template <class Flip>
int fair_roll(Flip&& fair, int sides) {
    (void)fair;
    return sides;  // TODO
}
