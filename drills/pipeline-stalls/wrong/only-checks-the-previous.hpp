#pragma once
#include <algorithm>
#include <iterator>
#include <span>

enum class Kind { Alu, Load, Store };
struct PipeOp { Kind kind; int dst, src1, src2; };

inline int total_cycles(std::span<const PipeOp> program, bool forwarding) {
    if (program.empty()) return 0;
    int usable[32] = {};  // the first cycle in which an EX can use each register
    int ex = 2;           // the EX cycle of the previous instruction; the first runs in cycle 3
    for (const PipeOp& op : program) {
        ++ex;
        for (const int src : {op.src1, op.src2})
            if (src != -1) ex = std::max(ex, usable[src]);
        std::fill(std::begin(usable), std::end(usable), 0);
        if (op.dst != -1) usable[op.dst] = ex + (!forwarding ? 3 : op.kind == Kind::Load ? 2 : 1);
    }
    return ex + 2;  // MEM and WB of the last instruction
}
