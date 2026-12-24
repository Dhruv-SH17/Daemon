#include "solution.hpp"
#include "harness.hpp"

SAMPLE("one step by hand") {
    CHECK_NEAR(binomial_price(Kind::call, Style::european, 100, 100, 0.05, 0.2, 1, 1), 12.1622849646, 1e-8);
}

SAMPLE("a European put and an American put") {
    CHECK_NEAR(binomial_price(Kind::put, Style::european, 100, 110, 0.08, 0.3, 1, 2), 13.1892682556, 1e-8);
    CHECK_NEAR(binomial_price(Kind::put, Style::american, 100, 110, 0.08, 0.3, 1, 2), 15.084589708, 1e-8);
}

TEST("more steps") {
    CHECK_NEAR(binomial_price(Kind::call, Style::european, 100, 100, 0.05, 0.2, 1, 2), 9.5405013386, 1e-8);
    CHECK_NEAR(binomial_price(Kind::put, Style::european, 100, 100, 0.05, 0.2, 1, 3), 6.166813542, 1e-8);
    CHECK_NEAR(binomial_price(Kind::put, Style::american, 100, 100, 0.05, 0.2, 1, 3), 6.4995598866, 1e-8);
    CHECK_NEAR(binomial_price(Kind::put, Style::american, 100, 100, 0.05, 0.2, 1, 500), 6.0888101107, 1e-8);
}

TEST("gets close to Black-Scholes") {
    CHECK_NEAR(binomial_price(Kind::call, Style::european, 100, 100, 0.05, 0.2, 1, 500), 10.4505835722, 0.005);
    CHECK_NEAR(binomial_price(Kind::put, Style::european, 100, 100, 0.05, 0.2, 1, 500), 5.5735260223, 0.005);
}

TEST("put-call parity holds on the tree") {
    for (int n : {1, 2, 7, 50}) {
        const double c = binomial_price(Kind::call, Style::european, 100, 95, 0.03, 0.25, 0.5, n);
        const double p = binomial_price(Kind::put, Style::european, 100, 95, 0.03, 0.25, 0.5, n);
        CHECK_NEAR(c - p, 100 - 95 * std::exp(-0.03 * 0.5), 1e-8);
    }
}

TEST("early exercise: useless for a call, immediate for a deep put") {
    for (int n : {1, 10, 101})
        CHECK_NEAR(binomial_price(Kind::call, Style::american, 100, 90, 0.05, 0.3, 1, n),
                   binomial_price(Kind::call, Style::european, 100, 90, 0.05, 0.3, 1, n), 1e-8);
    CHECK_NEAR(binomial_price(Kind::put, Style::american, 100, 130, 0.1, 0.2, 1, 200), 30, 1e-8);
}
