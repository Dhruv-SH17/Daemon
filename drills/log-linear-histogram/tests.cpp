#define JH_COUNT_ALLOCS
#include "solution.hpp"
#include "harness.hpp"
#include <memory>
#include <random>

namespace {
// The definition from the description, computed slowly.
std::uint64_t bucket_top(std::uint64_t v) {
    if (v < 32) return v;
    std::uint64_t low = 32;
    while (v / 2 >= low) low *= 2;
    const std::uint64_t width = low / 32;
    return low + (v - low) / width * width + (width - 1);
}
}  // namespace

SAMPLE("two values") {
    LatencyHistogram h;
    h.record(7);
    h.record(100);
    CHECK_EQ(h.count(), 2);
    CHECK_EQ(h.percentile(500), 7);
    CHECK_EQ(h.percentile(1000), 101);
}

TEST("empty") {
    LatencyHistogram h;
    CHECK_EQ(h.count(), 0);
    CHECK_EQ(h.percentile(500), 0);
    CHECK_EQ(h.percentile(1000), 0);
}

TEST("bucket edges across the whole range") {
    for (int bit = 0; bit < 64; ++bit) {
        for (int d = -2; d <= 2; ++d) {
            const std::uint64_t v = (std::uint64_t{1} << bit) + static_cast<std::uint64_t>(d);
            LatencyHistogram h;
            h.record(v);
            CHECK_MSG(h.percentile(1) == bucket_top(v), "wrong bucket for " + std::to_string(v) + ": expected " + std::to_string(bucket_top(v)) + ", got " + std::to_string(h.percentile(1)));
        }
    }
    LatencyHistogram h;
    h.record(UINT64_MAX);
    CHECK_EQ(h.percentile(1000), UINT64_MAX);
}

TEST("percentiles match sorted samples") {
    std::mt19937_64 rng(2);
    LatencyHistogram h;
    std::vector<std::uint64_t> all;
    for (int i = 0; i < 2000; ++i) {
        const std::uint64_t v = rng() >> (rng() % 60);
        all.push_back(v);
        h.record(v);
    }
    std::sort(all.begin(), all.end());
    for (int p = 1; p <= 1000; ++p) {
        const std::size_t rank = (all.size() * static_cast<std::size_t>(p) + 999) / 1000;
        CHECK_EQ(h.percentile(p), bucket_top(all[rank - 1]));
    }
}

TEST("p99 of 150 values") {
    LatencyHistogram h;
    for (int i = 0; i < 148; ++i) h.record(1);
    h.record(20);
    h.record(30);
    CHECK_EQ(h.percentile(986), 1);
    CHECK_EQ(h.percentile(990), 20);
    CHECK_EQ(h.percentile(999), 30);
}

TEST("merge adds counts") {
    LatencyHistogram a, b;
    for (int i = 0; i < 99; ++i) a.record(10);
    b.record(5000);
    a.merge(b);
    CHECK_EQ(a.count(), 100);
    CHECK_EQ(b.count(), 1);
    CHECK_EQ(a.percentile(990), 10);
    CHECK_EQ(a.percentile(1000), bucket_top(5000));
}

TEST("no allocations") {
    const auto before = jh::alloc_count();
    LatencyHistogram a, b;
    for (std::uint64_t v = 1; v < 1'000'000'000; v *= 3) a.record(v);
    b.merge(a);
    jh::do_not_optimize(b.percentile(990));
    CHECK_EQ(jh::alloc_count() - before, 0u);
}
