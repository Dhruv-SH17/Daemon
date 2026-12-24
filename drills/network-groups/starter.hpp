#pragma once
#include <cstddef>

class Network {
public:
    explicit Network(std::size_t n) { (void)n; }  // TODO

    bool link(std::size_t a, std::size_t b) {
        (void)a, (void)b;  // TODO
        return false;
    }

    bool connected(std::size_t a, std::size_t b) {
        (void)a, (void)b;  // TODO
        return false;
    }

    std::size_t group_size(std::size_t a) {
        (void)a;  // TODO
        return 0;
    }

    std::size_t groups() const { return 0; }  // TODO
};
