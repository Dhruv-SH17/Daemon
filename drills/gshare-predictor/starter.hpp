#pragma once
#include <cstdint>
#include <vector>

class Gshare {
public:
    explicit Gshare(int bits) { (void)bits; }  // TODO

    bool predict(std::uint64_t pc) const {
        (void)pc;  // TODO
        return false;
    }

    void update(std::uint64_t pc, bool taken) {
        (void)pc; (void)taken;  // TODO
    }
};
