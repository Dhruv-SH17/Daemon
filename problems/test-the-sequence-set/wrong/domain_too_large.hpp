#pragma once
#include <cstdint>
#include <random>
#include <set>

// Compares with a model, but the ranges almost never meet.
template <class Set>
void check_sequence_set(auto& expect) {
    std::mt19937_64 rng(1);
    Set s;
    std::set<std::uint64_t> model;
    for (int i = 0; i < 2000; ++i) {
        const std::uint64_t first = rng() % 1'000'000'000'000;
        s.add(first, first + 2);
        for (std::uint64_t x = first; x <= first + 2; ++x) model.insert(x);
        expect(s.contains(first + 1), "just added");
        expect(s.count() == model.size(), "count");
    }
}
