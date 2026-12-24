#pragma once
#include <algorithm>
#include <vector>

inline double game_value(const std::vector<double>& payoffs, int rolls, double fee) {
    (void)payoffs; (void)rolls; (void)fee;
    return 0;  // TODO
}

inline bool should_reroll(const std::vector<double>& payoffs, double shown, int rolls_left, double fee) {
    (void)payoffs; (void)shown; (void)rolls_left; (void)fee;
    return false;  // TODO
}
