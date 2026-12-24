#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <memory>
#include <random>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

struct Order {
    int id;
    double price;
    Order(int i, double p) : id(i), price(p) {}
};

SAMPLE("acquire constructs an object in the pool") {
    ObjectPool<Order, 4> pool;
    CHECK_EQ(pool.size(), 0);
    CHECK_EQ(pool.capacity(), 4);
    Order* a = pool.acquire(1, 99.5);
    CHECK(a != nullptr);
    CHECK_EQ(a->id, 1);
    CHECK_EQ(a->price, 99.5);
    CHECK_EQ(pool.size(), 1);
    pool.release(a);
    CHECK_EQ(pool.size(), 0);
}

SAMPLE("an exhausted pool returns nullptr, and reuses the last released slot") {
    ObjectPool<Order, 2> pool;
    Order* a = pool.acquire(1, 99.5);
    Order* b = pool.acquire(2, 99.6);
    CHECK(a != nullptr);
    CHECK(b != nullptr);
    CHECK(pool.acquire(3, 99.7) == nullptr);
    CHECK_EQ(pool.size(), 2);
    pool.release(a);
    Order* c = pool.acquire(4, 99.8);
    CHECK_MSG(c == a, "the most recently released slot wasn't reused first");
    CHECK_EQ(c->id, 4);
    CHECK_EQ(b->id, 2);
    pool.release(b);
    pool.release(c);
}

struct Tracked {
    static inline int live = 0, constructed = 0;
    std::string text;
    explicit Tracked(std::string s) : text(std::move(s)) { ++live; ++constructed; }
    ~Tracked() { --live; }
};

TEST("objects are constructed and destroyed exactly once") {
    {
        ObjectPool<Tracked, 3> pool;
        CHECK_EQ(Tracked::constructed, 0);
        const std::string text(100, 't');
        Tracked* p[3];
        for (auto& x : p) {
            x = pool.acquire(text);
            CHECK(x != nullptr);
            CHECK_EQ(x->text, text);
        }
        CHECK(pool.acquire(text) == nullptr);
        CHECK_EQ(Tracked::constructed, 3);
        CHECK_EQ(Tracked::live, 3);
        pool.release(p[1]);
        CHECK_EQ(Tracked::live, 2);
        pool.release(nullptr);
        CHECK_EQ(pool.size(), 2);
        pool.release(p[0]);
        pool.release(p[2]);
        CHECK_EQ(Tracked::live, 0);
        CHECK_EQ(pool.size(), 0);
    }
    CHECK_EQ(Tracked::live, 0);
}

TEST("slots are reused in last in, first out order") {
    ObjectPool<Order, 8> pool;
    std::vector<Order*> p;
    for (int i = 0; i < 8; ++i) p.push_back(pool.acquire(i, 0.0));
    for (Order* o : p) CHECK(o != nullptr);
    CHECK_EQ((std::set<Order*>(p.begin(), p.end()).size()), 8);
    for (std::size_t i : {3, 0, 7, 5}) pool.release(p[i]);
    for (std::size_t i : {5, 7, 0, 3})
        CHECK_MSG(pool.acquire(1, 0.0) == p[i], "slots weren't reused in last in, first out order");
    CHECK(pool.acquire(9, 0.0) == nullptr);
    for (Order* o : p) pool.release(o);
}

TEST("nothing is allocated after construction") {
    auto pool = std::make_unique<ObjectPool<Order, 1000>>();
    std::vector<Order*> live(1000);
    const auto before = jh::alloc_count();
    for (int round = 0; round < 5; ++round) {
        for (auto& o : live) {
            o = pool->acquire(round, 1.0);
            CHECK(o != nullptr);
        }
        CHECK(pool->acquire(0, 0.0) == nullptr);
        for (Order* o : live) pool->release(o);
    }
    CHECK_EQ(jh::alloc_count() - before, 0);
}

struct Bytes32 { long a, b, c, d; };

TEST("the free list lives inside the free slots") {
    CHECK_EQ(sizeof(Bytes32), 32);
    constexpr std::size_t limit = 1024 * 32 + 64;
    CHECK_MSG((sizeof(ObjectPool<Bytes32, 1024>) <= limit),
              "sizeof(ObjectPool<T, 1024>) is " + std::to_string(sizeof(ObjectPool<Bytes32, 1024>)) +
                  " for a 32-byte T (limit " + std::to_string(limit) + ")");
}

struct Fussy {
    char bytes[32];
    explicit Fussy(bool fail) {
        for (char& c : bytes) c = 0x5a;  // scribbles over whatever was in the slot
        jh::do_not_optimize(bytes);
        if (fail) throw std::runtime_error("rejected");
    }
};

TEST("a throwing constructor doesn't lose a slot or corrupt the pool") {
    ObjectPool<Fussy, 4> pool;
    for (int i = 0; i < 20; ++i) CHECK_THROWS_AS(pool.acquire(true), std::runtime_error);
    CHECK_EQ(pool.size(), 0);
    std::vector<Fussy*> p;
    for (int i = 0; i < 4; ++i) {
        Fussy* f = pool.acquire(false);
        CHECK_MSG(f != nullptr, "the pool ran out early: a failed acquire lost its slot");
        p.push_back(f);
        if (i < 3) CHECK_THROWS_AS(pool.acquire(true), std::runtime_error);
        CHECK_EQ(pool.size(), i + 1);
    }
    CHECK_EQ((std::set<Fussy*>(p.begin(), p.end()).size()), 4);
    CHECK(pool.acquire(true) == nullptr);  // exhausted, so nothing is constructed and nothing throws
    for (Fussy* f : p) pool.release(f);
}

// A linked chain whose constructor and destructor use the pool.
struct Chain {
    using Pool = ObjectPool<Chain, 8>;
    Pool& pool;
    int depth;
    Chain* next;
    Chain(Pool& p, int d) : pool(p), depth(d), next(d > 1 ? p.acquire(p, d - 1) : nullptr) {}
    ~Chain() { pool.release(next); }
};

TEST("constructors and destructors may use the pool") {
    Chain::Pool pool;
    for (int round = 0; round < 3; ++round) {
        Chain* c = pool.acquire(pool, 8);
        CHECK(c != nullptr);
        CHECK_EQ(pool.size(), 8);
        CHECK(pool.acquire(pool, 1) == nullptr);
        std::set<Chain*> seen;
        int expected = 8;
        for (Chain* n = c; n; n = n->next) {
            CHECK_MSG(seen.insert(n).second, "a nested acquire returned a slot that was already in use");
            CHECK_EQ(n->depth, expected--);
        }
        CHECK_EQ(expected, 0);
        pool.release(c);
        CHECK_EQ(pool.size(), 0);
    }
}

struct alignas(64) Line {
    char c;
    explicit Line(char x) : c(x) {}
};

template <class T, std::size_t N>
void check_small_type() {
    ObjectPool<T, N> pool;
    std::vector<T*> p;
    for (std::size_t i = 0; i < N; ++i) {
        p.push_back(pool.acquire(static_cast<char>(i)));
        CHECK(p.back() != nullptr);
        CHECK_EQ(reinterpret_cast<std::uintptr_t>(p.back()) % alignof(T), 0);
    }
    CHECK(pool.acquire(char{}) == nullptr);
    for (T* x : p) pool.release(x);
}

TEST("tiny, over-aligned and move-only types, and a capacity of one") {
    check_small_type<char, 5>();
    check_small_type<char, 1>();
    check_small_type<Line, 5>();
    ObjectPool<std::unique_ptr<int>, 1> pool;
    auto* p = pool.acquire(std::make_unique<int>(5));
    CHECK(p != nullptr);
    CHECK_EQ(**p, 5);
    CHECK(pool.acquire(nullptr) == nullptr);
    pool.release(p);
}

TEST("random use never hands out a live slot") {
    ObjectPool<Order, 64> pool;
    std::mt19937 rng(99);
    std::vector<std::pair<Order*, int>> live;
    for (int step = 0; step < 50'000; ++step) {
        if (rng() % 2) {
            Order* o = pool.acquire(step, 0.5);
            CHECK_EQ(o == nullptr, live.size() == 64);
            if (o) live.emplace_back(o, step);
        } else if (!live.empty()) {
            const std::size_t i = rng() % live.size();
            CHECK_EQ(live[i].first->id, live[i].second);
            pool.release(live[i].first);
            live[i] = live.back();
            live.pop_back();
        }
        CHECK_EQ(pool.size(), live.size());
    }
    for (auto [o, id] : live) {
        CHECK_EQ(o->id, id);
        pool.release(o);
    }
}

// Times acquire + release with a single free slot, the worst case for anything that searches.
template <std::size_t N>
double ns_when_nearly_full() {
    static ObjectPool<Order, N> pool;
    std::vector<Order*> held;
    while (Order* o = pool.acquire(1, 1.0)) held.push_back(o);
    CHECK_EQ(held.size(), N);
    pool.release(held.back());
    held.pop_back();
    constexpr int kOps = 20'000;
    const double ns = jh::best_ns(5, [] {
        for (int i = 0; i < kOps; ++i) {
            Order* o = pool.acquire(i, 1.0);
            jh::do_not_optimize(o);
            pool.release(o);
        }
    });
    for (Order* o : held) pool.release(o);
    return ns / kOps;
}

PERF_TEST("the cost doesn't depend on the capacity") {
    const double small = ns_when_nearly_full<16>();
    const double large = ns_when_nearly_full<65536>();
    jh::metric("acquire + release, capacity 16", small, "ns");
    jh::metric("acquire + release, capacity 65536", large, "ns");
    CHECK_MSG(large < small * 10 + 50, "acquire or release gets slower as the capacity grows");
}
