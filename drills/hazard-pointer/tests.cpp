#include "solution.hpp"
#include "harness.hpp"
#include <thread>

struct Config {
    explicit Config(int v) : a(v), b(v) { ++alive; }
    ~Config() { a = b = -1; --alive; }
    Config(const Config&) = delete;
    Config& operator=(const Config&) = delete;
    int a, b;
    static inline std::atomic<int> alive{0};
};

SAMPLE("an object in use is kept, then freed") {
    {
        HazardCell<Config> cell(std::make_unique<Config>(1), 2);
        const Config& c = cell.acquire(0);
        cell.update(std::make_unique<Config>(2));
        CHECK_EQ(cell.retired(), 1);
        CHECK_EQ(c.a, 1);
        cell.release(0);
        cell.update(std::make_unique<Config>(3));
        CHECK_EQ(cell.retired(), 0);
        CHECK_EQ(Config::alive.load(), 1);
        CHECK_EQ(cell.acquire(1).a, 3);
        cell.release(1);
    }
    CHECK_EQ(Config::alive.load(), 0);
}

TEST("only objects in use are kept") {
    {
        HazardCell<Config> cell(std::make_unique<Config>(0), 3);
        const Config& a = cell.acquire(0);
        for (int i = 1; i <= 5; ++i) cell.update(std::make_unique<Config>(i));
        const Config& b = cell.acquire(2);
        for (int i = 6; i <= 10; ++i) cell.update(std::make_unique<Config>(i));
        CHECK_EQ(cell.retired(), 2);
        CHECK_EQ(Config::alive.load(), 3);
        CHECK_EQ(a.b, 0);
        CHECK_EQ(b.b, 5);
        cell.release(0);
        cell.update(std::make_unique<Config>(11));
        CHECK_EQ(cell.retired(), 1);
        CHECK_EQ(b.a, 5);
        cell.release(2);
    }
    CHECK_MSG(Config::alive == 0, "the destructor left objects behind");
}

TEST("two readers of one object") {
    HazardCell<Config> cell(std::make_unique<Config>(1), 2);
    const Config& a = cell.acquire(0);
    cell.acquire(1);
    cell.release(1);
    cell.update(std::make_unique<Config>(2));
    CHECK_EQ(a.a, 1);
    CHECK_EQ(cell.retired(), 1);
    cell.release(0);
}

THREAD_TEST("no reader sees a freed object") {
    constexpr std::size_t kReaders = 3;
    {
        HazardCell<Config> cell(std::make_unique<Config>(1), kReaders);
        std::atomic<bool> done{false};
        std::vector<std::thread> readers;
        for (std::size_t r = 0; r < kReaders; ++r)
            readers.emplace_back([&, r] {
                int last = 0;
                while (!done.load(std::memory_order_relaxed)) {
                    const Config& c = cell.acquire(r);
                    CHECK_MSG(c.a > 0 && c.a == c.b, "a reader saw an object that had been freed");
                    CHECK_MSG(c.a >= last, "a reader went back to an older object");
                    last = c.a;
                    cell.release(r);
                }
            });
        for (int i = 2; i <= 60'000; ++i) {
            cell.update(std::make_unique<Config>(i));
            CHECK_MSG(cell.retired() <= kReaders, "more objects are waiting than there are readers");
        }
        done.store(true, std::memory_order_relaxed);
        for (auto& r : readers) r.join();
    }
    CHECK_EQ(Config::alive.load(), 0);
}
