#pragma once
#include <span>
#include <vector>

struct Instr {
    int latency;
    std::vector<int> deps;
};

inline int critical_path(std::span<const Instr> code) {
    (void)code;  // TODO
    return 0;
}

inline int min_cycles(std::span<const Instr> code, int width) {
    (void)code; (void)width;  // TODO
    return 0;
}
