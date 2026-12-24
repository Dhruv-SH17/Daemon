#include "solution.hpp"
#include "harness.hpp"

SAMPLE("a value passed on") {
    CHECK_EQ(hazards({1, 2, 3}, {4, 1, 5}), RAW);
    CHECK_EQ(hazards({1, 2, 3}, {2, 1, 1}), RAW | WAR);
}

TEST("each hazard alone") {
    CHECK_EQ(hazards({1, 2, 3}, {4, 5, 1}), RAW);
    CHECK_EQ(hazards({1, 2, 3}, {3, 4, 5}), WAR);
    CHECK_EQ(hazards({1, 2, 3}, {1, 4, 5}), WAW);
    CHECK_EQ(hazards({1, 2, 3}, {4, 2, 3}), 0u);  // two reads never conflict
}

TEST("missing operands") {
    CHECK_EQ(hazards({-1, 1, 2}, {-1, 3, 4}), 0u);   // two stores
    CHECK_EQ(hazards({-1, 1, 2}, {3, 4, -1}), 0u);
    CHECK_EQ(hazards({1, -1, -1}, {-1, 2, 3}), 0u);
    CHECK_EQ(hazards({0, -1, -1}, {-1, 0, -1}), RAW);  // register 0 is an ordinary register here
}

TEST("renaming and swapping") {
    constexpr unsigned true_dependency = after_renaming({1, 2, 3}, {1, 2, 1});
    constexpr unsigned only_a_name = after_renaming({1, 2, 3}, {1, 4, 5});
    CHECK_EQ(true_dependency, RAW);
    CHECK_EQ(only_a_name, 0u);
    CHECK_EQ(hazards({1, 1, 2}, {1, 1, 3}), RAW | WAR | WAW);
    CHECK_EQ(after_renaming({1, 1, 2}, {1, 1, 3}), RAW);
    CHECK(can_swap({1, 2, 3}, {4, 2, 3}));
    CHECK(!can_swap({1, 2, 3}, {3, 4, 5}));
    CHECK(!can_swap({1, 2, 3}, {1, 4, 5}));
    CHECK(!can_swap({1, 2, 3}, {4, 1, 5}));
}

TEST("can_swap agrees with running both orders") {
    // With distinct results per instruction and register contents, the final registers differ exactly when order matters.
    const auto run = [](Op a, Op b) {
        long r[4] = {3, 5, 7, 11};
        const auto exec = [&](Op o, long k) {
            const long x = o.src1 < 0 ? 0 : r[o.src1], y = o.src2 < 0 ? 0 : r[o.src2];
            if (o.dst >= 0) r[o.dst] = k + 1000 * x + 77777 * y;
        };
        exec(a, 1000003);
        exec(b, 5000011);
        return std::vector<long>(r, r + 4);
    };
    const auto run_swapped = [](Op a, Op b) {
        long r[4] = {3, 5, 7, 11};
        const auto exec = [&](Op o, long k) {
            const long x = o.src1 < 0 ? 0 : r[o.src1], y = o.src2 < 0 ? 0 : r[o.src2];
            if (o.dst >= 0) r[o.dst] = k + 1000 * x + 77777 * y;
        };
        exec(b, 5000011);
        exec(a, 1000003);
        return std::vector<long>(r, r + 4);
    };
    for (int i = 0; i < 125; ++i)
        for (int j = 0; j < 125; ++j) {
            const Op a{i % 5 - 1, i / 5 % 5 - 1, i / 25 - 1}, b{j % 5 - 1, j / 5 % 5 - 1, j / 25 - 1};
            // A store's inputs matter too, but registers can't show that, so only compare ops that write.
            if (a.dst < 0 || b.dst < 0) continue;
            CHECK_EQ(can_swap(a, b), run(a, b) == run_swapped(a, b));
        }
}
