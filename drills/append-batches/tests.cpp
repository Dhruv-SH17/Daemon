#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"

static std::vector<long> times(const std::vector<Tick>& v) {
    std::vector<long> out;
    for (const Tick& t : v) out.push_back(t.time);
    return out;
}

SAMPLE("appends in order") {
    std::vector<Tick> h{{1, 10.0}};
    const Tick batch[] = {{2, 10.5}, {3, 11.0}};
    append(h, batch);
    CHECK_EQ(times(h), (std::vector<long>{1, 2, 3}));
    CHECK_EQ(h[2].price, 11.0);
}

SAMPLE("a vector appended to itself") {
    std::vector<Tick> h{{1, 10.0}, {2, 10.5}};
    append(h, h);
    CHECK_EQ(times(h), (std::vector<long>{1, 2, 1, 2}));
}

TEST("part of itself, with and without spare capacity") {
    for (std::size_t capacity : {3, 100}) {
        std::vector<Tick> h;
        h.reserve(capacity);
        for (long i = 0; i < 3; ++i) h.push_back({i, 1.0});
        append(h, std::span<const Tick>(h).subspan(1, 2));
        CHECK_EQ(times(h), (std::vector<long>{0, 1, 2, 1, 2}));
    }
}

TEST("many small batches need few allocations") {
    std::vector<Tick> h;
    Tick batch[10] = {};
    const auto before = jh::alloc_count();
    for (long i = 0; i < 10'000; ++i) {
        for (long j = 0; j < 10; ++j) batch[j].time = i * 10 + j;
        const auto now = jh::alloc_count();
        append(h, batch);
        CHECK(jh::alloc_count() - now <= 1);
    }
    CHECK(jh::alloc_count() - before <= 30);
    CHECK_EQ(h.size(), 100'000);
    CHECK_EQ(h[54'321].time, 54'321);
}

TEST("one batch larger than double the capacity") {
    std::vector<Tick> h{{0, 0}};
    std::vector<Tick> batch(1000, Tick{7, 1.0});
    const auto before = jh::alloc_count();
    append(h, batch);
    CHECK_EQ(jh::alloc_count() - before, 1);
    CHECK_EQ(h.size(), 1001);
}

TEST("empty batches and spare capacity never allocate") {
    std::vector<Tick> h;
    h.reserve(8);
    const Tick t[] = {{1, 1.0}};
    const auto before = jh::alloc_count();
    append(h, {});
    for (int i = 0; i < 8; ++i) append(h, t);
    append(h, {});
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_EQ(h.size(), 8);
}
