#pragma once
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <string>

// One fill, and what the keeper should show after it.
struct Step {
    std::int64_t qty, price;
    std::int64_t position;
    double average, realised;
};

template <class Keeper>
void run_steps(auto& expect, const std::string& name, std::initializer_list<Step> steps) {
    Keeper k;
    int n = 0;
    for (const Step& s : steps) {
        k.fill(s.qty, s.price);
        const std::string at = name + ", fill " + std::to_string(++n);
        expect(k.position() == s.position, at + ": position");
        expect(std::abs(k.average_price() - s.average) < 0.01, at + ": average price");
        expect(std::abs(k.realised() - s.realised) < 0.01, at + ": realised");
    }
}

template <class Keeper>
void check_position_keeper(auto& expect) {
    const Keeper fresh;
    expect(fresh.position() == 0 && fresh.average_price() == 0 && fresh.realised() == 0, "a new keeper is empty");

    auto run = [&](const char* name, std::initializer_list<Step> steps) { run_steps<Keeper>(expect, name, steps); };

    run("add", {{100, 50, 100, 50, 0}, {300, 54, 400, 53, 0}});
    run("reduce", {{100, 50, 100, 50, 0}, {-40, 53, 60, 50, 120}, {-10, 45, 50, 50, 70}});
    run("close", {{10, 50, 10, 50, 0}, {-10, 60, 0, 0, 100}});
}
