#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>

enum class Side { buy, sell };

class Position {
public:
    void on_fill(Side side, std::int64_t qty, double price) {
        (void)side; (void)qty; (void)price;  // TODO
    }

    std::int64_t quantity() const { return 0; }  // TODO
    double average_price() const { return 0; }   // TODO
    double realised() const { return 0; }        // TODO
    double unrealised(double mark) const {
        (void)mark;  // TODO
        return 0;
    }
};
