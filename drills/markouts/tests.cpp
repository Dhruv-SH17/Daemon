#include "solution.hpp"
#include "harness.hpp"
#include <random>

using Fills = std::vector<Fill>;
using Mids = std::vector<Mid>;
static const Mids mids{{0, 100.0}, {10, 101.0}, {20, 99.0}};

SAMPLE("the example") {
    const Fills fills{{2, Side::buy, 100.5, 10}, {6, Side::sell, 100.0, 30}};
    const auto m = average_markout(fills, mids, 10);
    CHECK(m.has_value());
    CHECK_NEAR(*m, -0.625, 1e-9);
}

SAMPLE("a fill whose result isn't known yet is left out") {
    const Fills fills{{2, Side::buy, 100.5, 10}, {15, Side::buy, 100.0, 1000}};
    CHECK_NEAR(*average_markout(fills, mids, 10), 0.5, 1e-9);
    CHECK(!average_markout(Fills{{15, Side::buy, 100.0, 1}}, mids, 10));
}

TEST("exact times") {
    CHECK_NEAR(*average_markout(Fills{{10, Side::buy, 100.0, 1}}, mids, 0), 1, 1e-9);
    CHECK_NEAR(*average_markout(Fills{{9, Side::buy, 100.0, 1}}, mids, 0), 0, 1e-9);
    CHECK_NEAR(*average_markout(Fills{{10, Side::sell, 100.0, 1}}, mids, 10), 1, 1e-9);  // the last mid
    const Mids same{{5, 1.0}, {5, 2.0}, {5, 3.0}};
    CHECK_NEAR(*average_markout(Fills{{5, Side::buy, 0.0, 1}}, same, 0), 3, 1e-9);
}

TEST("nothing to measure") {
    CHECK(!average_markout({}, mids, 5));
    CHECK(!average_markout(Fills{{1, Side::buy, 1.0, 1}}, {}, 5));
    const Mids late{{100, 5.0}, {200, 6.0}};
    CHECK(!average_markout(Fills{{1, Side::buy, 1.0, 1}}, late, 5));
    CHECK_NEAR(*average_markout(Fills{{1, Side::buy, 1.0, 1}, {99, Side::buy, 1.0, 1}}, late, 5), 4, 1e-9);
}

TEST("large quantities") {
    const Fills fills{{0, Side::buy, 99.0, 4'000'000'000u}, {1, Side::buy, 98.0, 4'000'000'000u}};
    CHECK_NEAR(*average_markout(fills, mids, 0), 1.5, 1e-9);
}

TEST("random data matches a direct search") {
    std::mt19937 rng(8);
    for (int round = 0; round < 300; ++round) {
        Mids ms;
        Fills fs;
        std::int64_t t = static_cast<std::int64_t>(rng() % 20);
        for (int i = 0; i < 40; ++i) ms.push_back({t += static_cast<std::int64_t>(rng() % 4), static_cast<double>(rng() % 100)});
        t = 0;
        for (int i = 0; i < 40; ++i)
            fs.push_back({t += static_cast<std::int64_t>(rng() % 4), rng() % 2 ? Side::buy : Side::sell, static_cast<double>(rng() % 100), static_cast<std::uint32_t>(1 + rng() % 9)});
        const std::int64_t h = static_cast<std::int64_t>(rng() % 15);
        double total = 0, units = 0;
        for (const Fill& f : fs) {
            const Mid* found = nullptr;
            for (const Mid& m : ms) if (m.t_ns <= f.t_ns + h) found = &m;
            if (!found || f.t_ns + h > ms.back().t_ns) continue;
            total += (f.side == Side::buy ? 1 : -1) * (found->price - f.price) * f.qty;
            units += f.qty;
        }
        const auto got = average_markout(fs, ms, h);
        CHECK_EQ(got.has_value(), units > 0);
        if (got) CHECK_NEAR(*got, total / units, 1e-9);
    }
}

TEST("200,000 fills and mids") {
    constexpr int n = 200'000;
    Mids ms;
    Fills fs;
    for (int i = 0; i < n; ++i) {
        ms.push_back({i, 100.0 + i % 2});
        fs.push_back({i, Side::buy, 100.0, 1});
    }
    CHECK_NEAR(*average_markout(fs, ms, 0), 0.5, 1e-9);
}
