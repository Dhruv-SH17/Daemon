#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<std::uint64_t>;
namespace {
void expect(const V& ids, std::uint64_t a, std::uint64_t b) {
    const auto got = unmatched(ids);
    CHECK_EQ(got.first, a);
    CHECK_EQ(got.second, b);
}
}  // namespace

SAMPLE("the example") { expect({5, 9, 5, 3, 7, 7}, 3, 9); }

SAMPLE("zero can be unmatched") { expect({4, 0}, 0, 4); }

TEST("IDs that differ only in the highest or lowest bit") {
    expect({1ULL << 63, 6, 0, 6}, 0, 1ULL << 63);
    expect({~0ULL, ~0ULL - 1}, ~0ULL - 1, ~0ULL);
    expect({12, 4, 8, 8}, 4, 12);
}

TEST("random IDs") {
    std::mt19937_64 rng(34);
    for (int round = 0; round < 2000; ++round) {
        std::uint64_t a = rng() % 64, b = rng() % 64;
        if (a == b) b += 64;
        V v{a, b};
        for (int i = 0; i < 10; ++i) {
            const auto x = 200 + rng() % 1000;
            v.push_back(x), v.push_back(x);
        }
        std::shuffle(v.begin(), v.end(), rng);
        expect(v, std::min(a, b), std::max(a, b));
    }
}

TEST("1,000,002 IDs") {
    V v;
    for (std::uint64_t i = 0; i < 500'000; ++i) v.push_back(i * 7919), v.push_back(i * 7919);
    v.push_back(3), v.push_back(1);
    expect(v, 1, 3);
}
