#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

class TwoBitCounter {
public:
    bool predict() const { return false; }    // TODO
    void update(bool taken) { (void)taken; }  // TODO
};

struct Branch { std::uint64_t pc; bool taken; };

inline std::size_t mispredictions(std::span<const Branch> trace, std::size_t table_size) {
    (void)trace; (void)table_size;  // TODO
    return 0;
}
