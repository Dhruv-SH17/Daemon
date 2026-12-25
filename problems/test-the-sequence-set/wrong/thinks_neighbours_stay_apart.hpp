#pragma once
#include <cstdint>

template <class Set>
void check_sequence_set(auto& expect) {
    Set s;
    s.add(1, 3);
    s.add(4, 6);
    expect(s.ranges() == 2, "they don't overlap, so there are two");
}
