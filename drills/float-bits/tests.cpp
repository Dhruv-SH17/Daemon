#include "solution.hpp"
#include "harness.hpp"
#include <cfloat>
#include <cmath>
#include <random>

static const double kInf = std::numeric_limits<double>::infinity();

SAMPLE("ulp_distance") {
    CHECK_EQ(ulp_distance(1.0, 1.0), 0);
    CHECK_EQ(ulp_distance(0.1 + 0.2, 0.3), 1);
    CHECK_EQ(ulp_distance(0.3, 0.1 + 0.2), 1);
}

SAMPLE("order_key") {
    CHECK(order_key(-1.0) < order_key(1.0));
    CHECK(order_key(-2.0) < order_key(-1.0));
    CHECK_EQ(order_key(0.0), 0);
    CHECK_EQ(order_key(-0.0), 0);
}

SAMPLE("load from any address") {
    alignas(8) std::byte buf[24] = {};
    const double d = 101.25;
    std::memcpy(buf + 3, &d, sizeof d);
    CHECK_EQ(load<double>(buf + 3), 101.25);
    const std::uint32_t n = 0xDEADBEEF;
    std::memcpy(buf + 13, &n, sizeof n);
    CHECK_EQ(load<std::uint32_t>(buf + 13), 0xDEADBEEFu);
}

TEST("sorted doubles give sorted keys") {
    const double v[] = {-kInf, -DBL_MAX, -1e10, -1.5, -1.0, -DBL_MIN, -DBL_TRUE_MIN, 0.0,
                        DBL_TRUE_MIN, DBL_MIN, 1.0, 1.5, 1e10, DBL_MAX, kInf};
    for (std::size_t i = 1; i < std::size(v); ++i) CHECK(order_key(v[i - 1]) < order_key(v[i]));
}

TEST("neighbours are one step apart, on both sides of zero") {
    std::mt19937_64 rng(7);
    for (int i = 0; i < 20'000; ++i) {
        const double x = std::ldexp(static_cast<double>(static_cast<std::int64_t>(rng())), static_cast<int>(rng() % 200) - 100);
        CHECK_EQ(order_key(std::nextafter(x, kInf)) - order_key(x), 1);
        CHECK_EQ(ulp_distance(x, std::nextafter(x, -kInf)), 1);
    }
    CHECK_EQ(ulp_distance(-DBL_TRUE_MIN, DBL_TRUE_MIN), 2);
}

TEST("the largest distance") {
    CHECK_EQ(ulp_distance(-kInf, kInf), 0xFFE0000000000000u);
    CHECK_EQ(ulp_distance(kInf, -kInf), 0xFFE0000000000000u);
}
