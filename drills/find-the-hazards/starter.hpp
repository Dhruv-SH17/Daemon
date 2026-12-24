#pragma once

struct Op { int dst, src1, src2; };

enum Hazard : unsigned { RAW = 1, WAR = 2, WAW = 4 };

constexpr unsigned hazards(Op first, Op second) {
    (void)first; (void)second;  // TODO
    return 0;
}

constexpr unsigned after_renaming(Op first, Op second) {
    (void)first; (void)second;  // TODO
    return 0;
}

constexpr bool can_swap(Op first, Op second) {
    (void)first; (void)second;  // TODO
    return false;
}
