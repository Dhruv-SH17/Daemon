#pragma once
#include <algorithm>
#include <vector>

inline double game_value(const std::vector<double>& payoffs, int rolls, double fee) {
    double value = 0;  // of the game with the rolls considered so far
    for (int left = 1; left <= rolls; ++left) {
        double sum = 0, average = 0;
        for (double x : payoffs) average += x / static_cast<double>(payoffs.size());
        for (double x : payoffs) sum += left == 1 ? x : (x >= average - fee ? x : value - fee);
        value = sum / static_cast<double>(payoffs.size());
    }
    return value;
}

inline bool should_reroll(const std::vector<double>& payoffs, double shown, int rolls_left, double fee) {
    return rolls_left > 0 && game_value(payoffs, rolls_left, fee) - fee > shown;
}
