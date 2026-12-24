#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <random>
using V = std::vector<std::string>;

SAMPLE("the example") {
    SymbolSearch s;
    s.trade("AAPL", 500);
    s.trade("AMZN", 300);
    s.trade("AMD", 400);
    s.trade("MSFT", 900);
    CHECK_EQ(s.top("A"), (V{"AAPL", "AMD", "AMZN"}));
    s.trade("AMZN", 250);
    CHECK_EQ(s.top("A"), (V{"AMZN", "AAPL", "AMD"}));
    CHECK_EQ(s.top("AM"), (V{"AMZN", "AMD"}));
    CHECK_EQ(s.top("X"), V{});
}

SAMPLE("the empty prefix, and a symbol that is a prefix of another") {
    SymbolSearch s;
    CHECK_EQ(s.top(""), V{});
    s.trade("BA", 1);
    s.trade("BABA", 2);
    CHECK_EQ(s.top(""), (V{"BABA", "BA"}));
    CHECK_EQ(s.top("BA"), (V{"BABA", "BA"}));
    CHECK_EQ(s.top("BAB"), (V{"BABA"}));
    CHECK_EQ(s.top("BABAX"), V{});
}

TEST("equal volumes are alphabetical, whatever the order of arrival") {
    SymbolSearch s;
    for (const char* x : {"AD", "AC", "AE", "AB", "AA"}) s.trade(x, 10);
    CHECK_EQ(s.top("A"), (V{"AA", "AB", "AC"}));
    s.trade("AE", 1);
    CHECK_EQ(s.top("A"), (V{"AE", "AA", "AB"}));
}

TEST("a symbol overtakes from outside the top three") {
    SymbolSearch s;
    s.trade("A", 100), s.trade("AB", 90), s.trade("AC", 80), s.trade("AD", 1);
    s.trade("AD", 84);
    CHECK_EQ(s.top("A"), (V{"A", "AB", "AD"}));
    s.trade("AC", 50);
    CHECK_EQ(s.top("A"), (V{"AC", "A", "AB"}));
}

TEST("random trades match a full scan") {
    std::mt19937 rng(54);
    for (int round = 0; round < 60; ++round) {
        SymbolSearch s;
        std::map<std::string, std::int64_t> volume;
        for (int i = 0; i < 150; ++i) {
            std::string x(1 + rng() % 3, 'A');
            for (char& c : x) c = static_cast<char>('A' + rng() % 3);
            const std::int64_t v = 1 + static_cast<int>(rng() % 5);
            s.trade(x, v);
            volume[x] += v;
            std::string p(rng() % 4, 'A');
            for (char& c : p) c = static_cast<char>('A' + rng() % 3);
            std::vector<std::pair<std::int64_t, std::string>> all;
            for (const auto& [name, total] : volume) if (name.starts_with(p)) all.emplace_back(-total, name);
            std::sort(all.begin(), all.end());
            V want;
            for (std::size_t j = 0; j < all.size() && j < 3; ++j) want.push_back(all[j].second);
            CHECK_MSG(s.top(p) == want, "top(\"" + p + "\"): expected " + jh::show(want) + ", got " + jh::show(s.top(p)));
        }
    }
}

TEST("100,000 symbols, 200,000 trades and 200,000 short searches") {
    const auto name = [](int i) {
        std::string x = "Q";
        for (int k = 0; k < 4; ++k, i /= 26) x += static_cast<char>('A' + i % 26);
        return x;
    };
    SymbolSearch s;
    for (int i = 0; i < 100'000; ++i) s.trade(name(i), 1);
    for (int i = 0; i < 100'000; ++i) {
        s.trade(name(i), 1 + i);  // each one takes the lead
        CHECK_EQ(s.top("Q").at(0), name(i));
        CHECK_EQ(s.top("").size(), 3);
    }
}
