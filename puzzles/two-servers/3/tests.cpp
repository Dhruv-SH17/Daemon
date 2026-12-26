#define JH_COUNT_ALLOCS
#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <bit>
#include <cstdint>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

namespace {
using Ids = std::vector<std::uint64_t>;

Summary summary_of(const Ids& ids) {
    Summary s;
    for (const std::uint64_t id : ids) s.add(id);
    return s;
}

std::string text(Ids ids) {
    std::sort(ids.begin(), ids.end());
    std::string s = "{";
    for (std::size_t i = 0; i < ids.size(); ++i) s += (i ? ", " : "") + std::to_string(ids[i]);
    return s + "}";
}

std::string text(const std::optional<Differences>& d) {
    return d ? "only here " + text(d->only_here) + ", only there " + text(d->only_there) : "nullopt";
}

void check_differences(const Summary& a, const Summary& b, const std::optional<Differences>& expected) {
    CHECK_EQ(text(a.differences(b)), text(expected));
}
}

TEST("the order doesn't matter") {
    const Summary a = summary_of({101, 102, 103}), b = summary_of({103, 101, 102});
    CHECK(a.same(b));
    CHECK(b.same(a));
}

SAMPLE("an id that's removed is forgotten") {
    Summary a = summary_of({101, 102, 103}), b = summary_of({101, 102});
    CHECK(!a.same(b));
    a.remove(103);
    CHECK(a.same(b));
    a.add(103);
    CHECK(!a.same(b));
}

TEST("empty sets, and the smallest and largest ids") {
    CHECK(Summary{}.same(Summary{}));
    CHECK(!summary_of({0}).same(Summary{}));
    CHECK(!summary_of({UINT64_MAX}).same(Summary{}));
    CHECK(!summary_of({0, 5}).same(summary_of({5})));
    Summary s = summary_of({0, UINT64_MAX});
    s.remove(0);
    s.remove(UINT64_MAX);
    CHECK(s.same(Summary{}));
}

TEST("small sets that are easy to confuse") {
    CHECK(!summary_of({1, 2, 3}).same(Summary{}));
    CHECK(!summary_of({1, 6}).same(summary_of({3, 4})));
    CHECK(!summary_of({1, 2}).same(summary_of({4, 7})));
    CHECK(!summary_of({1, 4, 6, 7}).same(summary_of({2, 3, 5, 8})));
}

TEST("larger sets with matching counts, sums and more") {
    // Splitting 0 to 2^k - 1 by whether the number of 1 bits is even gives two sets with the same count, XOR, sum,
    // sum of squares, and so on up to the power k - 1.
    for (int k = 3; k <= 12; ++k)
        for (const std::uint64_t step : {1ull, 10ull, 4096ull}) {
            Ids even, odd;
            for (std::uint64_t i = 0; i < (1ull << k); ++i) (std::popcount(i) % 2 ? odd : even).push_back(1'000'000 + i * step);
            CHECK_MSG(!summary_of(even).same(summary_of(odd)), "two different sets of " + std::to_string(even.size()) + " ids look the same");
        }
}

TEST("every pair of small sets is told apart") {
    std::vector<Summary> all;
    for (unsigned chosen = 0; chosen < 256; ++chosen) {
        Summary s;
        for (std::uint64_t id = 0; id < 8; ++id)
            if (chosen >> id & 1) s.add(id);
        all.push_back(s);
    }
    for (std::size_t a = 0; a < all.size(); ++a)
        for (std::size_t b = a + 1; b < all.size(); ++b) CHECK_MSG(!all[a].same(all[b]), "two different sets of ids below 8 look the same");
}

TEST("a day of random changes matches a real set") {
    std::mt19937_64 rng(1);
    std::set<std::uint64_t> model;
    Summary s;
    for (int step = 0; step < 20'000; ++step) {
        const std::uint64_t id = 5'000'000 + rng() % 500;
        if (model.erase(id)) s.remove(id);
        else model.insert(id), s.add(id);
        if (step % 100) continue;
        Ids ids(model.begin(), model.end());
        std::shuffle(ids.begin(), ids.end(), rng);
        CHECK(s.same(summary_of(ids)));
        ids.back() ^= 1ull << (rng() % 64);
        CHECK(!s.same(summary_of(ids)));
    }
}

TEST("the summary is small, complete in itself, and never grows") {
    CHECK_MSG(sizeof(Summary) <= 8192, "a Summary is " + std::to_string(sizeof(Summary)) + " bytes, and the limit is 8192");
    CHECK_MSG(std::is_trivially_copyable_v<Summary>, "a Summary must be trivially copyable, so that its bytes can be sent");
    const auto before = jh::alloc_count();
    Summary a, b;
    for (std::uint64_t id = 0; id < 1000; ++id) a.add(id), b.add(1000 - 1 - id);
    a.remove(0), a.add(0);
    const bool same = a.same(b);
    CHECK_MSG(jh::alloc_count() == before, "add, remove and same must not allocate");
    CHECK(same);
}

SAMPLE("one id is missing") {
    const Summary a = summary_of({101, 102, 103}), b = summary_of({103, 101});
    check_differences(a, b, Differences{{102}, {}});
    check_differences(b, a, Differences{{}, {102}});
    check_differences(a, a, Differences{});
}

TEST("the missing id can be any number") {
    for (const std::uint64_t id : {std::uint64_t{0}, std::uint64_t{1}, std::uint64_t{1} << 63, UINT64_MAX}) {
        const Summary with = summary_of({7, id, 9}), without = summary_of({9, 7});
        check_differences(with, without, Differences{{id}, {}});
        check_differences(without, with, Differences{{}, {id}});
        check_differences(summary_of({id}), Summary{}, Differences{{id}, {}});
    }
}

TEST("one id missing from a large set, after changes") {
    std::mt19937_64 rng(2);
    Summary full;
    for (std::uint64_t id = 0; id < 100'000; ++id) full.add(id * 3);
    for (int round = 0; round < 1000; ++round) {
        Summary less = full;
        const std::uint64_t id = rng() % 100'000 * 3;
        less.remove(id);
        check_differences(full, less, Differences{{id}, {}});
        check_differences(less, full, Differences{{}, {id}});
        less.add(id);
        check_differences(full, less, Differences{});
    }
}

SAMPLE("differences on both sides") {
    const Summary a = summary_of({101, 102, 103, 104}), b = summary_of({101, 104, 105});
    check_differences(a, b, Differences{{102, 103}, {105}});
    check_differences(b, a, Differences{{105}, {102, 103}});
}

namespace {
// Two sets that share `common`, with `count` more ids split between them.
struct Pair {
    Summary a, b;
    Differences expected;
};

Pair make_pair_with(const Summary& common, std::size_t count, std::mt19937_64& rng, int kind) {
    Pair p{common, common, {}};
    std::set<std::uint64_t> ids;
    const std::uint64_t start = 1'000'000 + rng() % 1'000'000'000;
    while (ids.size() < count) {
        if (kind == 0) ids.insert(start + ids.size());             // a run of ids, as if a message was lost
        else if (kind == 1) ids.insert(start + ids.size() * 1024);  // evenly spaced
        else ids.insert(rng() | 1ull << 63);                        // anywhere
    }
    const std::uint64_t split = rng() % 4;  // all on one side, all on the other, or mixed
    for (const std::uint64_t id : ids) {
        const bool here = split == 0 || (split > 1 && rng() % 2);
        (here ? p.a : p.b).add(id);
        (here ? p.expected.only_here : p.expected.only_there).push_back(id);
    }
    return p;
}

Summary large_set() {
    Summary s;
    for (std::uint64_t id = 0; id < 100'000; ++id) s.add(id);
    return s;
}
}

TEST("up to 50 differences are nearly always listed") {
    std::mt19937_64 rng(4);
    const Summary common = large_set();
    int gave_up = 0;
    for (int round = 0; round < 1000; ++round) {
        const Pair p = make_pair_with(common, 50, rng, round % 3);
        const auto actual = p.a.differences(p.b);
        if (!actual) ++gave_up;
        else CHECK_EQ(text(actual), text(p.expected));
        CHECK(!p.a.same(p.b));
    }
    CHECK_MSG(gave_up <= 20, "gave up " + std::to_string(gave_up) + " times in 1,000 with 50 differences. At most 10 is expected, and more than 20 fails");
}

TEST("any number up to 50") {
    std::mt19937_64 rng(5);
    const Summary common = large_set();
    int gave_up = 0;
    for (int round = 0; round < 1000; ++round) {
        const Pair p = make_pair_with(common, static_cast<std::size_t>(round % 51), rng, round % 3);
        const auto actual = p.a.differences(p.b);
        if (!actual) ++gave_up;
        else CHECK_EQ(text(actual), text(p.expected));
    }
    CHECK_MSG(gave_up <= 20, "gave up " + std::to_string(gave_up) + " times in 1,000 with at most 50 differences. At most 10 is expected, and more than 20 fails");
}

TEST("too many differences never give a wrong list") {
    std::mt19937_64 rng(6);
    const Summary common = large_set();
    for (const std::size_t count : {51, 80, 150, 200, 250, 300, 400, 1000, 5000})
        for (int round = 0; round < 12; ++round) {
            const Pair p = make_pair_with(common, count, rng, round % 3);
            const auto actual = p.a.differences(p.b);
            CHECK_MSG(!actual || text(actual) == text(p.expected), "a wrong or partial list for " + std::to_string(count) + " differences");
        }
    CHECK_MSG(!common.differences(Summary{}), "100,000 differences can't fit in a summary");
}
