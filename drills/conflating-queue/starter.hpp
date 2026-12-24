#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

struct Quote { std::int64_t bid = 0; std::int64_t ask = 0; };

class ConflatingQueue {
public:
    explicit ConflatingQueue(std::size_t symbols) { (void)symbols; }  // TODO

    void publish(std::uint32_t symbol, Quote q) {
        (void)symbol; (void)q;  // TODO
    }

    bool pop(std::uint32_t& symbol, Quote& q) {
        (void)symbol; (void)q;  // TODO
        return false;
    }

    std::size_t waiting() const { return 0; }  // TODO
};
