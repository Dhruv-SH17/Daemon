#pragma once
#include <cstdint>

template <class Set>
void check_sequence_set(auto& expect) {
    Set s;
    s.add(10, 20);
    s.add(30, 40);
    expect(s.ranges() == 2, "two ranges");
    expect(s.count() == 22, "22 numbers");
    s.add(15, 32);
    expect(s.ranges() == 1, "merged");
    expect(s.count() == 31, "31 numbers");
    s.add(41, 50);
    expect(s.ranges() == 1, "touching");
    expect(s.first_missing(12) == 51, "first missing");
    expect(!s.contains(9) && s.contains(10) && s.contains(50) && !s.contains(51), "edges");
}
