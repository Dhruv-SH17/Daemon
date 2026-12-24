#pragma once
#include <algorithm>
#include <cstddef>
#include <span>
#include <vector>

struct Instr {
    int latency;
    std::vector<int> deps;
};

inline int critical_path(std::span<const Instr> code) {
    std::vector<int> ready(code.size());  // the cycle in which each result is ready
    int last = 0;
    for (std::size_t i = 0; i < code.size(); ++i) {
        const int start = last;
        ready[i] = start + code[i].latency;
        last = std::max(last, ready[i]);
    }
    return last;
}

inline int min_cycles(std::span<const Instr> code, int width) {
    const int n = static_cast<int>(code.size());
    const int to_start_all = n / width + (n % width != 0);
    return std::max(critical_path(code), to_start_all);
}
