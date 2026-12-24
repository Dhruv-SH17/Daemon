#pragma once
#include <span>

enum class Kind { Alu, Load, Store };
struct PipeOp { Kind kind; int dst, src1, src2; };

inline int total_cycles(std::span<const PipeOp> program, bool forwarding) {
    (void)program; (void)forwarding;  // TODO
    return 0;
}
