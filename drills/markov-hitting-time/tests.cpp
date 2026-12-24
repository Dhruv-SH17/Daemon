#include "solution.hpp"
#include "harness.hpp"
#include <random>
#include <string>

using Matrix = std::vector<std::vector<double>>;

static void check_close(const std::vector<double>& got, const std::vector<double>& want) {
    CHECK_EQ(got.size(), want.size());
    for (std::size_t i = 0; i < got.size(); ++i)
        CHECK_MSG(std::abs(got[i] - want[i]) <= 1e-7 * std::max(1.0, want[i]),
                  "from state " + std::to_string(i) + ": got " + jh::show(got[i]) + ", expected " + jh::show(want[i]));
}

SAMPLE("two heads in a row") {
    check_close(expected_steps({{0.5, 0.5, 0}, {0.5, 0, 0.5}, {0, 0, 1}}, {false, false, true}), {6, 4, 0});
}

TEST("already there") {
    check_close(expected_steps({{1}}, {true}), {0});
    check_close(expected_steps({{0.5, 0.5}, {0.5, 0.5}}, {true, true}), {0, 0});
}

TEST("the target comes first, and its own row is ignored") {
    check_close(expected_steps({{0, 1, 0}, {0.25, 0.75, 0}, {0, 1, 0}}, {true, false, false}), {0, 4, 5});
}

TEST("an ant on a cube, looking for the opposite corner") {
    Matrix p(8, std::vector<double>(8, 0.0));
    for (std::size_t v = 0; v < 8; ++v) for (std::size_t b = 0; b < 3; ++b) p[v][v ^ (1u << b)] = 1.0 / 3;
    std::vector<bool> target(8, false);
    target[7] = true;
    check_close(expected_steps(p, target), {10, 9, 9, 7, 9, 7, 7, 0});
}

TEST("gambler's ruin with 200 states: i * (N - i) steps") {
    const std::size_t n = 200;
    Matrix p(n, std::vector<double>(n, 0.0));
    std::vector<bool> target(n, false);
    std::vector<double> want(n);
    target[0] = target[n - 1] = true;
    p[0][0] = p[n - 1][n - 1] = 1;
    for (std::size_t i = 1; i + 1 < n; ++i) p[i][i - 1] = p[i][i + 1] = 0.5;
    for (std::size_t i = 0; i < n; ++i) want[i] = static_cast<double>(i * (n - 1 - i));
    check_close(expected_steps(p, target), want);
}

TEST("a state that is very hard to leave") {
    const double q = 1.0 / 1048576;  // exact in binary
    check_close(expected_steps({{1 - q, q}, {0, 1}}, {false, true}), {1048576, 0});
}

TEST("random chains satisfy the equations") {
    std::mt19937 rng(11);
    for (int g = 0; g < 100; ++g) {
        const std::size_t n = 2 + rng() % 12;
        Matrix p(n, std::vector<double>(n));
        std::vector<bool> target(n, false);
        target[rng() % n] = true;
        if (rng() % 2) target[rng() % n] = true;
        for (auto& row : p) {
            double sum = 0;
            for (double& x : row) sum += x = static_cast<double>(1 + rng() % 100);
            for (double& x : row) x /= sum;
        }
        const auto e = expected_steps(p, target);
        CHECK_EQ(e.size(), n);
        for (std::size_t s = 0; s < n; ++s) {
            double want = 0;
            if (!target[s]) {
                want = 1;
                for (std::size_t t = 0; t < n; ++t) want += p[s][t] * e[t];
            }
            CHECK_NEAR(e[s], want, 1e-7 * std::max(1.0, want));
        }
    }
}
