#pragma once
#include <cstddef>
#include <cstdint>
#include <stdexcept>

class RollingMedian {
public:
    explicit RollingMedian(std::size_t window) { (void)window; }  // TODO

    void add(std::int64_t price) {
        (void)price;  // TODO
    }

    std::size_t size() const { return 0; }  // TODO

    double median() const { return 0; }  // TODO
};
