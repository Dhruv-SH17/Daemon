#include "solution.hpp"
#include "harness.hpp"
#include <thread>

static std::atomic<int> g_loads{0};
static std::shared_ptr<const Instrument> load(int id) {
    ++g_loads;
    return std::make_shared<const Instrument>(Instrument{id, "instrument " + std::to_string(id)});
}

SAMPLE("callers share one object") {
    InstrumentCache cache(load);
    auto a = cache.get(7);
    auto b = cache.get(7);
    CHECK_EQ(a->id, 7);
    CHECK(a == b);
    CHECK_EQ(g_loads.load(), 1);
}

SAMPLE("the cache doesn't keep it alive") {
    InstrumentCache cache(load);
    auto a = cache.get(7);
    CHECK_EQ(a.use_count(), 1);
    std::weak_ptr<const Instrument> watch = a;
    a.reset();
    CHECK(watch.expired());
    auto again = cache.get(7);
    CHECK(again != nullptr);
    CHECK_EQ(again->id, 7);
    CHECK_EQ(g_loads.load(), 2);
}

TEST("different ids are separate") {
    InstrumentCache cache(load);
    auto a = cache.get(1), b = cache.get(2);
    CHECK_EQ(a->id, 1);
    CHECK_EQ(b->id, 2);
    b.reset();
    CHECK(cache.get(1) == a);
    CHECK_EQ(g_loads.load(), 2);
}

TEST("purge removes only dead entries") {
    InstrumentCache cache(load);
    auto keep = cache.get(1);
    cache.get(2);
    cache.get(3);
    CHECK_EQ(cache.purge(), 2);
    CHECK_EQ(cache.purge(), 0);
    CHECK(cache.get(1) == keep);
    CHECK_EQ(g_loads.load(), 3);
}

THREAD_TEST("many threads get and drop the same ids") {
    InstrumentCache cache(load);
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t)
        threads.emplace_back([&, t] {
            for (int i = 0; i < 2000; ++i) {
                auto p = cache.get((i + t) % 5);
                CHECK_EQ(p->id, (i + t) % 5);
                if (i % 50 == 0) cache.purge();
            }
        });
    for (auto& t : threads) t.join();
}

THREAD_TEST("one load while the object is alive") {
    InstrumentCache cache(load);
    std::vector<std::shared_ptr<const Instrument>> got(4);
    std::vector<std::thread> threads;
    for (std::size_t t = 0; t < 4; ++t) threads.emplace_back([&, t] { got[t] = cache.get(9); });
    for (auto& t : threads) t.join();
    for (auto& p : got) CHECK(p == got[0]);
    CHECK_EQ(g_loads.load(), 1);
}
