#pragma once

struct Op { int dst, src1, src2; };

enum Hazard : unsigned { RAW = 1, WAR = 2, WAW = 4 };

constexpr bool reads(Op op, int reg) { return reg != -1 && (op.src1 == reg || op.src2 == reg); }

constexpr unsigned hazards(Op first, Op second) {
    unsigned found = 0;
    if (reads(second, first.dst)) found |= WAR;
    if (reads(first, second.dst)) found |= RAW;
    if (first.dst != -1 && first.dst == second.dst) found |= WAW;
    return found;
}

// WAR and WAW only reuse a name. RAW passes a value, which renaming can't remove.
constexpr unsigned after_renaming(Op first, Op second) { return hazards(first, second) & RAW; }

constexpr bool can_swap(Op first, Op second) { return hazards(first, second) == 0; }
