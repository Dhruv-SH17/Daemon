#include "solution.hpp"
#include "harness.hpp"
#include <random>

static std::size_t wrong_guesses(Gshare& g, std::uint64_t pc, const std::vector<bool>& outcomes) {
    std::size_t wrong = 0;
    for (const bool taken : outcomes) {
        wrong += g.predict(pc) != taken;
        g.update(pc, taken);
    }
    return wrong;
}

SAMPLE("the address and the history choose the counter") {
    Gshare g(4);
    CHECK_EQ(g.predict(0), false);
    g.update(0, true);
    CHECK_EQ(g.predict(1), true);
    CHECK_EQ(g.predict(0), false);
}

TEST("learns to alternate") {
    std::vector<bool> outcomes;
    for (int i = 0; i < 1000; ++i) outcomes.push_back(i % 2 == 0);
    Gshare g(8);
    CHECK_MSG(wrong_guesses(g, 1234, outcomes) <= 10, "should be right nearly every time once it has warmed up");
}

TEST("learns a loop of five, including its exit") {
    std::vector<bool> outcomes;
    for (int i = 0; i < 5000; ++i) outcomes.push_back(i % 5 != 4);
    Gshare g(8);
    CHECK_MSG(wrong_guesses(g, 77, outcomes) <= 30, "should be right nearly every time once it has warmed up");
}

TEST("predict changes nothing, and high address bits are ignored") {
    Gshare g(3);
    g.update(5, true);
    for (int i = 0; i < 100; ++i) CHECK_EQ(g.predict(4), true);
    CHECK_EQ(g.predict(0xFFFF'FFFF'FFFF'FFF8ull | 4), true);
}

TEST("random branches match a simple model") {
    std::mt19937_64 rng(9);
    for (const int bits : {1, 2, 5, 12, 20}) {
        const std::size_t size = std::size_t{1} << bits;
        Gshare g(bits);
        std::vector<int> counters(size, 1);
        std::vector<int> recent(static_cast<std::size_t>(bits), 0);  // newest first
        for (int i = 0; i < 20000; ++i) {
            const std::uint64_t pc = rng() % 64;
            std::size_t history = 0;
            for (std::size_t b = 0; b < recent.size(); ++b) history += static_cast<std::size_t>(recent[b]) << b;
            int& c = counters[(pc ^ history) % size];
            CHECK_EQ(g.predict(pc), c >= 2);
            const bool taken = rng() % 4 != 0;
            g.update(pc, taken);
            c = std::clamp(c + (taken ? 1 : -1), 0, 3);
            recent.insert(recent.begin(), taken);
            recent.pop_back();
        }
    }
}
