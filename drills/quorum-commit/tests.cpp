#include "solution.hpp"
#include "harness.hpp"
#include <random>

using V = std::vector<std::uint64_t>;

SAMPLE("three of five nodes") {
    CHECK_EQ(advance_commit({5, 3, 4, 1, 1}, {1, 1, 2, 2, 2}, 2, 1), 3);
}

SAMPLE("an entry from an old term") {
    CHECK_EQ(advance_commit({5, 2, 2, 1, 1}, {1, 1, 2, 2, 2}, 2, 1), 1);
}

TEST("half of an even cluster isn't a majority") {
    CHECK_EQ(advance_commit({4, 4, 1, 1}, {1, 1, 1, 1}, 1, 0), 1);
    CHECK_EQ(advance_commit({4, 4, 3, 1}, {1, 1, 1, 1}, 1, 0), 3);
    CHECK_EQ(advance_commit({2, 0}, {1, 1}, 1, 0), 0);
}

TEST("one node, and an empty log") {
    CHECK_EQ(advance_commit({3}, {1, 1, 1}, 1, 0), 3);
    CHECK_EQ(advance_commit({0, 0, 0}, {}, 4, 0), 0);
}

TEST("the commit index never goes back") {
    CHECK_EQ(advance_commit({6, 2, 2}, {3, 3, 3, 3, 3, 3}, 3, 5), 5);
}

TEST("committing a new entry carries the old ones with it") {
    CHECK_EQ(advance_commit({4, 4, 2}, {1, 1, 1, 3}, 3, 0), 4);
}

TEST("matches the definition") {
    std::mt19937 rng(7);
    for (int round = 0; round < 5000; ++round) {
        V terms;
        std::uint64_t term = 1;
        for (std::size_t i = rng() % 8; i > 0; --i) terms.push_back(term += rng() % 2);
        const std::uint64_t current = term + rng() % 2;
        V match;
        for (std::size_t i = 1 + rng() % 7; i > 0; --i) match.push_back(rng() % (terms.size() + 1));
        const std::uint64_t commit = rng() % (terms.size() + 1);
        std::uint64_t want = commit;
        for (std::uint64_t n = commit + 1; n <= terms.size(); ++n) {
            const auto have = static_cast<std::size_t>(std::count_if(match.begin(), match.end(), [&](std::uint64_t m) { return m >= n; }));
            if (have * 2 > match.size() && terms[n - 1] == current) want = n;
        }
        const std::uint64_t got = advance_commit(match, terms, current, commit);
        CHECK_MSG(got == want, "match " + jh::show(match) + ", terms " + jh::show(terms) + ", current term " + std::to_string(current) + ", commit " + std::to_string(commit) + ": expected " + std::to_string(want) + ", got " + std::to_string(got));
    }
}
