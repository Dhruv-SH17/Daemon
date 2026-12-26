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

SAMPLE("the order doesn't matter") {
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
    CHECK_MSG(sizeof(Summary) <= 64, "a Summary is " + std::to_string(sizeof(Summary)) + " bytes, and the limit is 64");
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

SAMPLE("more than one difference") {
    const Summary a = summary_of({101, 102, 103});
    check_differences(a, summary_of({101}), std::nullopt);
    check_differences(a, summary_of({101, 102, 104}), std::nullopt);
}

TEST("several differences that add up to one") {
    check_differences(summary_of({1, 2, 9}), summary_of({4, 9}), std::nullopt);
    check_differences(summary_of({9}), summary_of({9, 1, 2, 3}), std::nullopt);
    check_differences(summary_of({1, 2, 3, 9}), summary_of({9}), std::nullopt);
    check_differences(summary_of({1, 2}), summary_of({4, 7}), std::nullopt);
    std::mt19937_64 rng(3);
    for (int round = 0; round < 5000; ++round) {
        // Between 2 and 9 different ids, each on one side.
        std::set<std::uint64_t> ids;
        for (const std::size_t count = 2 + rng() % 8; ids.size() < count;) ids.insert(rng() % 64);
        Summary a = summary_of({1000, 1001}), b = a;
        for (const std::uint64_t id : ids) (rng() % 2 ? a : b).add(id);
        check_differences(a, b, std::nullopt);
    }
}
