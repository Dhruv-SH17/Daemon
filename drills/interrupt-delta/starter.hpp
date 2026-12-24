#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

struct IrqRise {
    std::string irq;
    std::uint64_t rise;
    std::string description;
};

inline std::vector<IrqRise> interrupts_on(std::string_view before, std::string_view after, int cpu) {
    (void)before, (void)after, (void)cpu;  // TODO
    return {};
}
