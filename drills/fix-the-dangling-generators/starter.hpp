#pragma once
#include <cstddef>
#include <generator>
#include <string>

inline std::generator<std::string> fields(const std::string& message) {
    std::size_t start = 0;
    while (true) {
        const std::size_t bar = message.find('|', start);
        if (bar == std::string::npos) break;
        co_yield message.substr(start, bar - start);
        start = bar + 1;
    }
    co_yield message.substr(start);
}

inline std::generator<long> ladder(long best, long tick) {
    auto prices = [best, tick]() -> std::generator<long> {
        for (long price = best;; price -= tick) co_yield price;
    };
    return prices();
}
