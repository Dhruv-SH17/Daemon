#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>

enum class Side { buy, sell };

class Position {
public:
    void on_fill(Side side, std::int64_t qty, double price) {
        const std::int64_t change = side == Side::buy ? qty : -qty;
        const std::int64_t after = qty_ + change;
        if (qty_ == 0 || (qty_ > 0) == (change > 0)) {  // adds
            const double units = static_cast<double>(std::abs(qty_));
            average_ = (average_ * units + price * static_cast<double>(qty)) / (units + static_cast<double>(qty));
        } else {  // reduces, closes or flips
            const std::int64_t closed = std::min(qty, std::abs(qty_));
            const double sign = qty_ > 0 ? 1 : -1;
            realised_ += sign * (price - average_) * static_cast<double>(closed);
            if (after == 0) average_ = 0;
            else if ((after > 0) != (qty_ > 0)) average_ = price;  // the rest is a new position
        }
        qty_ = after;
    }

    std::int64_t quantity() const { return qty_; }
    double average_price() const { return average_; }
    double realised() const { return realised_; }
    double unrealised(double mark) const { return static_cast<double>(qty_) * (mark - average_); }

private:
    std::int64_t qty_ = 0;
    double average_ = 0;
    double realised_ = 0;
};
