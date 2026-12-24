#include "solution.hpp"
#include "harness.hpp"

SAMPLE("10,000 doubles for 3 threads") {
    const Range a = part(10000, 8, 3, 0), b = part(10000, 8, 3, 1), c = part(10000, 8, 3, 2);
    CHECK_EQ(a.begin, 0u);
    CHECK_EQ(a.end, 3584u);
    CHECK_EQ(b.begin, 3584u);
    CHECK_EQ(b.end, 7168u);
    CHECK_EQ(c.begin, 7168u);
    CHECK_EQ(c.end, 10000u);
}

static void check_split(std::size_t n, std::size_t elem, std::size_t threads) {
    const std::string where = " (n = " + std::to_string(n) + ", " + std::to_string(elem) + " bytes, " + std::to_string(threads) + " threads)";
    const std::size_t per_page = 4096 / elem, pages = (n + per_page - 1) / per_page;
    std::size_t next = 0;
    for (std::size_t i = 0; i < threads; ++i) {
        const Range r = part(n, elem, threads, i);
        CHECK_MSG(r.begin == next, "part " + std::to_string(i) + " doesn't begin where the last one ended" + where);
        CHECK_MSG(r.end >= r.begin && r.end <= n, "part " + std::to_string(i) + " has a bad end" + where);
        CHECK_MSG(r.end == n || r.end % per_page == 0, "part " + std::to_string(i) + " ends in the middle of a page" + where);
        const std::size_t got = (r.end - r.begin + per_page - 1) / per_page;
        const std::size_t want = pages / threads + (i < pages % threads ? 1 : 0);
        CHECK_MSG(got == want, "part " + std::to_string(i) + " has " + std::to_string(got) + " pages, expected " + std::to_string(want) + where);
        next = r.end;
    }
    CHECK_MSG(next == n, "the parts don't cover the whole array" + where);
}

TEST("small, empty and uneven arrays") {
    for (const std::size_t elem : {1, 8, 64, 4096})
        for (const std::size_t n : {0, 1, 2, 511, 512, 513, 4095, 4096, 4097, 20000})
            for (std::size_t threads = 1; threads <= 9; ++threads) check_split(n, elem, threads);
}

TEST("a very large array") {
    check_split(std::size_t{1} << 40, 8, 64);
    check_split((std::size_t{1} << 40) + 1, 8, 63);
}
