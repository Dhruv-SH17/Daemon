#include "solution.hpp"
#include "harness.hpp"
#include <climits>
#include <string>

SAMPLE("two dice") {
    const auto p = sum_distribution(2, 6);
    CHECK_EQ(p.size(), std::size_t{13});
    CHECK_NEAR(p[7], 6.0 / 36, 1e-12);
    CHECK_NEAR(p[1], 0, 1e-12);
    CHECK_NEAR(p[2], 1.0 / 36, 1e-12);
    CHECK_NEAR(p[12], 1.0 / 36, 1e-12);
}

SAMPLE("at least 10 with two dice") { CHECK_NEAR(chance_at_least(2, 6, 10), 6.0 / 36, 1e-12); }

TEST("no dice, one die, and one side") {
    CHECK_EQ(sum_distribution(0, 6), std::vector<double>{1.0});
    const auto one = sum_distribution(1, 4);
    CHECK_EQ(one.size(), std::size_t{5});
    CHECK_NEAR(one[0], 0, 1e-12);
    for (std::size_t s = 1; s <= 4; ++s) CHECK_NEAR(one[s], 0.25, 1e-12);
    const auto same = sum_distribution(5, 1);
    CHECK_EQ(same.size(), std::size_t{6});
    CHECK_NEAR(same[5], 1, 1e-12);
    CHECK_NEAR(same[4], 0, 1e-12);
}

TEST("totals outside the range") {
    CHECK_NEAR(chance_at_least(3, 6, INT_MIN), 1, 1e-12);
    CHECK_NEAR(chance_at_least(3, 6, 0), 1, 1e-12);
    CHECK_NEAR(chance_at_least(3, 6, 3), 1, 1e-12);
    CHECK_NEAR(chance_at_least(3, 6, 18), 1.0 / 216, 1e-12);
    CHECK_NEAR(chance_at_least(3, 6, 19), 0, 1e-12);
    CHECK_NEAR(chance_at_least(3, 6, INT_MAX), 0, 1e-12);
    CHECK_NEAR(chance_at_least(0, 6, 0), 1, 1e-12);
    CHECK_NEAR(chance_at_least(0, 6, 1), 0, 1e-12);
}

TEST("matches listing every outcome") {
    for (int sides = 2; sides <= 6; ++sides) {
        std::vector<int> count(static_cast<std::size_t>(4 * sides + 1));
        for (int a = 1; a <= sides; ++a) for (int b = 1; b <= sides; ++b)
            for (int c = 1; c <= sides; ++c) for (int d = 1; d <= sides; ++d) ++count[static_cast<std::size_t>(a + b + c + d)];
        const auto p = sum_distribution(4, sides);
        CHECK_EQ(p.size(), count.size());
        for (std::size_t s = 0; s < p.size(); ++s)
            CHECK_NEAR(p[s], count[s] / static_cast<double>(sides * sides * sides * sides), 1e-12);
    }
}

TEST("100 dice, against exact fractions") {
    CHECK_NEAR(sum_distribution(100, 6)[350], 0.02332260601534536, 1e-12);
    CHECK_NEAR(chance_at_least(100, 6, 400), 0.001823024308088837, 1e-12);
}

TEST("200 dice with 20 sides") {
    const auto p = sum_distribution(200, 20);
    CHECK_EQ(p.size(), std::size_t{4001});
    double total = 0, mean = 0;
    for (std::size_t s = 0; s < p.size(); ++s) { total += p[s]; mean += p[s] * static_cast<double>(s); }
    CHECK_NEAR(total, 1, 1e-12);
    CHECK_NEAR(mean, 2100, 1e-8);
}
