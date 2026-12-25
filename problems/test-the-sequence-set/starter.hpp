#pragma once
#include <cstdint>
#include <random>
#include <set>

// Set has add(first, last), contains(seq), count(), ranges() and first_missing(from).
template <class Set>
void check_sequence_set(auto& expect) {
    Set s;
    s.add(1, 3);
    s.add(7, 9);
    expect(s.first_missing(2) == 4, "4 is the first gap after 2");
    expect(s.ranges() == 2, "4 to 6 are still missing");
    // TODO: add checks until every broken version is caught
}
