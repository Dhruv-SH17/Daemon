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
        expect(k.average_price() == s.average, at + ": average price");
        expect(k.realised() == s.realised, at + ": realised");
    }
}

template <class Keeper>
void check_position_keeper(auto& expect) {
    const Keeper fresh;
    expect(fresh.position() == 0 && fresh.average_price() == 0 && fresh.realised() == 0, "a new keeper is empty");

    auto run = [&](const char* name, std::initializer_list<Step> steps) { run_steps<Keeper>(expect, name, steps); };

    // Each case is there for long and for short.
    run("add to a long", {{100, 50, 100, 50, 0}, {300, 54, 400, 53, 0}});
    run("add to a short", {{-100, 50, -100, 50, 0}, {-300, 54, -400, 53, 0}});
    run("an average between whole numbers", {{1, 10, 1, 10, 0}, {2, 11, 3, 32.0 / 3, 0}, {-1, 20, 2, 32.0 / 3, 28.0 / 3}, {-1, 13, 1, 32.0 / 3, 35.0 / 3}});

    run("reduce a long, at a profit then a loss", {{100, 50, 100, 50, 0}, {-40, 53, 60, 50, 120}, {-10, 45, 50, 50, 70}});
    run("reduce a short, at a profit then a loss", {{-100, 50, -100, 50, 0}, {40, 47, -60, 50, 120}, {10, 55, -50, 50, 70}});

    run("close a long, then start again", {{10, 50, 10, 50, 0}, {-10, 60, 0, 0, 100}, {5, 80, 5, 80, 100}, {-5, 81, 0, 0, 105}});
    run("close a short, then start again", {{-10, 50, -10, 50, 0}, {10, 40, 0, 0, 100}, {-5, 80, -5, 80, 100}});

    run("long to short", {{10, 50, 10, 50, 0}, {-25, 60, -15, 60, 100}, {15, 58, 0, 0, 130}});
    run("short to long", {{-10, 50, -10, 50, 0}, {25, 40, 15, 40, 100}, {-15, 42, 0, 0, 130}});

    run("a price of zero", {{10, 0, 10, 0, 0}, {10, 4, 20, 2, 0}, {-20, 0, 0, 0, -40}});
    run("negative prices", {{10, -5, 10, -5, 0}, {-5, -2, 5, -5, 15}, {-10, -8, -5, -8, 0}});

    run("a quantity of zero", {{0, 99, 0, 0, 0}, {10, 50, 10, 50, 0}, {0, 99, 10, 50, 0}, {-4, 51, 6, 50, 4}, {0, 99, 6, 50, 4}});
}
