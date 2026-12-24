#include "solution.hpp"
#include "harness.hpp"
#include <map>
#include <random>

using Names = std::vector<std::string>;

SAMPLE("one source file changed") {
    CHECK_EQ(rebuild_list({{"app", {"main.o", "book.o"}, 50},
                           {"main.o", {"main.cpp"}, 40},
                           {"book.o", {"book.cpp"}, 40},
                           {"main.cpp", {}, 10},
                           {"book.cpp", {}, 45}}),
             (Names{"book.o", "app"}));
}

SAMPLE("nothing to do") {
    CHECK_EQ(rebuild_list({{"app", {"a.o"}, 30}, {"a.o", {"a.cpp"}, 20}, {"a.cpp", {}, 10}}), Names{});
    CHECK_EQ(rebuild_list({}), Names{});
}

TEST("equal times aren't stale") {
    CHECK_EQ(rebuild_list({{"a.o", {"a.cpp"}, 10}, {"a.cpp", {}, 10}}), Names{});
}

TEST("a missing target is built, even from old sources") {
    CHECK_EQ(rebuild_list({{"a.cpp", {}, 10}, {"a.o", {"a.cpp"}, -1}, {"app", {"a.o"}, 99}}), (Names{"a.o", "app"}));
}

TEST("staleness travels through a long chain") {
    std::vector<Target> t{{"t0", {}, 1000}};
    Names want;
    for (int i = 1; i <= 200; ++i) {
        t.push_back({"t" + std::to_string(i), {"t" + std::to_string(i - 1)}, 500 + i});
        want.push_back("t" + std::to_string(i));
    }
    std::reverse(t.begin(), t.end());
    CHECK_EQ(rebuild_list(t), want);
}

TEST("cycles are reported") {
    CHECK_THROWS_AS(rebuild_list({{"a", {"a"}, 1}}), std::runtime_error);
    CHECK_THROWS_AS(rebuild_list({{"src", {}, 1}, {"ok", {"src"}, 2}, {"a", {"b", "src"}, 5}, {"b", {"c"}, 5}, {"c", {"a"}, 5}}), std::runtime_error);
}

TEST("a diamond isn't a cycle") {
    const Names r = rebuild_list({{"top", {"l", "r"}, 5}, {"l", {"base"}, 5}, {"r", {"base"}, 5}, {"base", {}, 9}});
    CHECK_EQ(r.size(), 3u);
    CHECK_EQ(r.back(), std::string("top"));
}

TEST("random graphs against a simple reference") {
    std::mt19937 rng(3);
    for (int round = 0; round < 300; ++round) {
        const int n = 1 + static_cast<int>(rng() % 12);
        std::vector<Target> t;
        std::vector<bool> stale;
        std::size_t expected = 0;
        for (int i = 0; i < n; ++i) {
            Target x{"n" + std::to_string(i), {}, static_cast<std::int64_t>(rng() % 6)};
            bool s = false;
            for (int j = 0; j < i; ++j) {
                if (rng() % 3) continue;
                x.deps.push_back("n" + std::to_string(j));
            }
            if (!x.deps.empty() && rng() % 8 == 0) { x.mtime = -1; s = true; }
            for (const auto& d : x.deps) {
                const std::size_t j = std::stoul(d.substr(1));
                s = s || stale[j] || t[j].mtime > x.mtime;
            }
            t.push_back(x);
            stale.push_back(s);
            expected += s;
        }
        std::shuffle(t.begin(), t.end(), rng);
        const Names r = rebuild_list(t);
        std::map<std::string, std::size_t> at;
        for (std::size_t i = 0; i < r.size(); ++i) at[r[i]] = i;
        CHECK_EQ(at.size(), r.size());
        CHECK_EQ(r.size(), expected);
        for (const auto& x : t) {
            CHECK_EQ(at.count(x.name), stale[std::stoul(x.name.substr(1))] ? 1u : 0u);
            if (!at.count(x.name)) continue;
            for (const auto& d : x.deps) CHECK_MSG(!at.count(d) || at[d] < at[x.name], x.name + " comes before " + d + ", which it needs");
        }
    }
}
