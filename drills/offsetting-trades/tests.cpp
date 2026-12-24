#include "solution.hpp"
#include "harness.hpp"
#include <random>
using V = std::vector<std::int64_t>;
using R = std::optional<std::pair<std::size_t, std::size_t>>;
namespace {
std::string text(const R& r) {
    return r ? "{" + std::to_string(r->first) + ", " + std::to_string(r->second) + "}" : "nullopt";
}
void expect(const V& v, const R& want) {
    const R got = first_offset(v);
    CHECK_MSG(got == want, "for " + jh::show(v) + ": expected " + text(want) + ", got " + text(got));
}
}  // namespace

SAMPLE("the examples") {
    expect({100, 50, -20, -50, -100}, std::pair{1, 3});
    expect({100, 50}, std::nullopt);
    expect({0, 7}, std::nullopt);
}

TEST("zeros, repeats and tiny inputs") {
    expect({}, std::nullopt);
    expect({0}, std::nullopt);
    expect({5, 0, 0}, std::pair{1, 2});
    expect({5, 5, 5, -5}, std::pair{2, 3});
    expect({-1'000'000'000'000, 3, 1'000'000'000'000}, std::pair{0, 2});
}

TEST("random trades match a full search") {
    std::mt19937 rng(1);
    for (int round = 0; round < 3000; ++round) {
        V v(rng() % 9);
        for (auto& x : v) x = static_cast<int>(rng() % 21) - 10;
        R want;
        for (std::size_t j = 0; j < v.size() && !want; ++j)
            for (std::size_t i = j; i-- > 0 && !want;)
                if (v[i] + v[j] == 0) want = std::pair{i, j};
        expect(v, want);
    }
}

TEST("200,000 trades with one match at the end") {
    V v(200'000);
    for (std::size_t i = 0; i < v.size(); ++i) v[i] = static_cast<std::int64_t>(i) + 1;
    v.back() = -7;
    expect(v, std::pair{std::size_t{6}, v.size() - 1});
}
