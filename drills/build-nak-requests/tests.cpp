#include "solution.hpp"
#include "harness.hpp"
#include <random>
#include <set>

using V = std::vector<std::uint64_t>;
static std::string text(const std::vector<Request>& r) {
    std::string s;
    for (std::size_t i = 0; i < r.size() && i < 20; ++i) s += "{" + std::to_string(r[i].first) + "," + std::to_string(r[i].count) + "}";
    return s;
}
using S = std::string;

SAMPLE("the example") {
    CHECK_EQ(text(build_requests(10, 20, V{12, 13, 17}, 2, 100)), S("{10,2}{14,2}{16,1}{18,2}"));
}

SAMPLE("nothing held, and nothing missing") {
    CHECK_EQ(text(build_requests(5, 9, V{}, 100, 10)), S("{5,4}"));
    CHECK_EQ(text(build_requests(5, 5, V{}, 100, 10)), S(""));
    CHECK_EQ(text(build_requests(5, 8, V{5, 6, 7}, 100, 10)), S(""));
}

TEST("holes at the start, middle and end") {
    CHECK_EQ(text(build_requests(1, 6, V{3}, 9, 9)), S("{1,2}{4,2}"));
    CHECK_EQ(text(build_requests(1, 4, V{1, 3}, 9, 9)), S("{2,1}"));
    CHECK_EQ(text(build_requests(1, 4, V{1, 2}, 9, 9)), S("{3,1}"));
}

TEST("splitting exactly") {
    CHECK_EQ(text(build_requests(0, 6, V{}, 3, 9)), S("{0,3}{3,3}"));
    CHECK_EQ(text(build_requests(0, 7, V{}, 3, 9)), S("{0,3}{3,3}{6,1}"));
    CHECK_EQ(text(build_requests(0, 3, V{}, 1, 9)), S("{0,1}{1,1}{2,1}"));
}

TEST("the limit on requests keeps the earliest") {
    CHECK_EQ(text(build_requests(0, 10, V{1, 3, 5}, 9, 2)), S("{0,1}{2,1}"));
    CHECK_EQ(text(build_requests(0, 10, V{}, 2, 3)), S("{0,2}{2,2}{4,2}"));
    CHECK_EQ(text(build_requests(0, 10, V{4}, 2, 0)), S(""));
}

TEST("a hole of trillions") {
    const std::uint64_t far = 5'000'000'000'000;
    CHECK_EQ(text(build_requests(1, far, V{far - 1}, 1000, 3)), S("{1,1000}{1001,1000}{2001,1000}"));
    CHECK_EQ(text(build_requests(1, far, V{}, far, 3)), S("{1,4999999999999}"));
}

TEST("random holes: requests cover exactly what is missing") {
    std::mt19937_64 rng(4);
    for (int round = 0; round < 2000; ++round) {
        const std::uint64_t next = rng() % 50, end = next + rng() % 60, max_count = 1 + rng() % 8;
        V held;
        for (std::uint64_t s = next; s < end; ++s) if (rng() % 3) held.push_back(s);
        const std::set<std::uint64_t> have(held.begin(), held.end());
        std::string expected;
        for (std::uint64_t s = next; s < end;) {
            if (have.count(s)) { ++s; continue; }
            std::uint64_t n = 0;
            while (s + n < end && !have.count(s + n) && n < max_count) ++n;
            expected += "{" + std::to_string(s) + "," + std::to_string(n) + "}";
            s += n;
        }
        std::string got;
        for (const Request& r : build_requests(next, end, held, max_count, 1000))
            got += "{" + std::to_string(r.first) + "," + std::to_string(r.count) + "}";
        CHECK_EQ(got, expected);
    }
}
