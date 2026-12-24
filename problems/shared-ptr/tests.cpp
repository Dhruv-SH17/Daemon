#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <atomic>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

struct Order {
    static inline std::atomic<int> live{0};
    int id;
    double price;
    Order(int i, double p) : id(i), price(p) { ++live; }
    Order(const Order&) = delete;
    ~Order() { --live; }
};

SAMPLE("copies share ownership") {
    {
        SharedPtr<Order> a(new Order(1, 99.5));
        CHECK_EQ(a.use_count(), 1);
        CHECK_EQ(a->id, 1);
        {
            SharedPtr<Order> b = a;
            CHECK_EQ(a.use_count(), 2);
            CHECK(a.get() == b.get());
        }
        CHECK_EQ(a.use_count(), 1);
        CHECK_EQ(Order::live.load(), 1);
    }
    CHECK_EQ(Order::live.load(), 0);
}

SAMPLE("WeakPtr observes without owning") {
    SharedPtr<Order> a = MakeShared<Order>(1, 99.5);
    CHECK(static_cast<bool>(a));
    WeakPtr<Order> w = a;
    CHECK_EQ(a.use_count(), 1);
    CHECK(!w.expired());
    {
        SharedPtr<Order> b = w.lock();
        CHECK(b.get() == a.get());
        CHECK_EQ(a.use_count(), 2);
    }
    a.reset();
    CHECK_EQ(Order::live.load(), 0);
    CHECK(w.expired());
    CHECK(!w.lock());
}

SAMPLE("MakeShared allocates once") {
    const auto before = jh::alloc_count();
    SharedPtr<Order> a = MakeShared<Order>(7, 1.5);
    CHECK(static_cast<bool>(a));
    CHECK_EQ(jh::alloc_count() - before, 1);
    CHECK_EQ(a->id, 7);
    CHECK_EQ((*a).price, 1.5);
}

TEST("empty pointers") {
    SharedPtr<int> a, b(a), c(std::move(a));
    CHECK(!a);
    CHECK(b.get() == nullptr);
    CHECK_EQ(c.use_count(), 0);
    b = c;
    b.reset();
    WeakPtr<int> w, x(w), y(b);
    w = x;
    CHECK(w.expired());
    CHECK(!y.lock());
    w.reset();
    CHECK(sizeof(SharedPtr<int>) <= 16);
    CHECK(sizeof(WeakPtr<int>) <= 16);
}

TEST("moves transfer ownership without changing the count") {
    CHECK(std::is_nothrow_move_constructible_v<SharedPtr<Order>>);
    CHECK(std::is_nothrow_move_assignable_v<SharedPtr<Order>>);
    SharedPtr<Order> a = MakeShared<Order>(1, 1.0);
    CHECK(static_cast<bool>(a));
    Order* p = a.get();
    SharedPtr<Order> b(std::move(a));
    CHECK(!a);
    CHECK_EQ(a.use_count(), 0);
    CHECK_EQ(b.use_count(), 1);
    SharedPtr<Order> c = MakeShared<Order>(2, 2.0);
    c = std::move(b);
    CHECK(c.get() == p);
    CHECK_EQ(c.use_count(), 1);
    CHECK(!b);
    CHECK_EQ(Order::live.load(), 1);
}

TEST("copy assignment, reset and self-assignment") {
    SharedPtr<Order> a = MakeShared<Order>(1, 1.0), b = MakeShared<Order>(2, 2.0);
    CHECK_EQ(Order::live.load(), 2);
    a = b;
    CHECK_EQ(Order::live.load(), 1);
    CHECK_EQ(a->id, 2);
    CHECK_EQ(b.use_count(), 2);
    auto& self = a;
    a = self;
    CHECK_EQ(b.use_count(), 2);
    a = std::move(self);
    CHECK_EQ(a->id, 2);
    CHECK_EQ(b.use_count(), 2);
    b.reset();
    CHECK(!b);
    CHECK_EQ(a.use_count(), 1);
    WeakPtr<Order> w(a), v;
    v = w;
    auto& weak_self = v;
    v = weak_self;
    v = std::move(weak_self);
    CHECK_EQ(v.lock()->id, 2);
    WeakPtr<Order> moved(std::move(w));
    CHECK(w.expired());
    CHECK_EQ(moved.lock()->id, 2);
}

TEST("custom deleters are type-erased and run once") {
    static int calls = 0;
    static int* seen = nullptr;
    int on_stack = 5;
    {
        SharedPtr<int> a(&on_stack, [](int* p) { ++calls; seen = p; });
        CHECK_EQ(*a, 5);
        WeakPtr<int> w = a;
        SharedPtr<int> b(new int(6));
        auto state = std::make_unique<int>(3);
        SharedPtr<int> c(new int(7), [s = std::move(state)](int* p) { calls += *s; delete p; });
        b = a;
        a = c;
        CHECK_EQ(*a, 7);
        CHECK_EQ(calls, 0);
        b.reset();
        CHECK_EQ(calls, 1);
        CHECK(seen == &on_stack);
        CHECK(w.expired());
        a.reset();
        CHECK_EQ(calls, 1);
        c.reset();
        CHECK_EQ(calls, 4);
    }
    CHECK_EQ(calls, 4);
}

struct Base {
    long base = 10;  // no virtual destructor, on purpose
};
struct Other {
    long other = 20;
};
struct Derived : Other, Base {  // Base isn't at offset 0
    static inline int destroyed = 0;
    std::string text = std::string(100, 'd');
    ~Derived() { ++destroyed; }
};

TEST("the object is destroyed as the type it was created with") {
    {
        SharedPtr<Base> a(new Derived);
        CHECK(static_cast<bool>(a));
        CHECK_EQ(a->base, 10);
    }
    CHECK_EQ(Derived::destroyed, 1);
    {
        SharedPtr<Derived> d = MakeShared<Derived>();
        SharedPtr<Base> b = d;
        CHECK_EQ(d.use_count(), 2);
        CHECK_EQ(b->base, 10);
        SharedPtr<Base> c = std::move(d);
        CHECK(!d);
        CHECK_EQ(b.use_count(), 2);
        CHECK_EQ(c->base, 10);
    }
    CHECK_EQ(Derived::destroyed, 2);
    CHECK((std::is_convertible_v<SharedPtr<Derived>, SharedPtr<Base>>));
}

TEST("the control block outlives the object while a WeakPtr exists") {
    for (int made = 0; made < 2; ++made) {
        const auto allocs = jh::alloc_count(), frees = jh::free_count();
        {
            WeakPtr<Order> w;
            {
                SharedPtr<Order> a = made ? MakeShared<Order>(1, 1.0) : SharedPtr<Order>(new Order(1, 1.0));
                CHECK(static_cast<bool>(a));
                w = a;
            }
            CHECK_EQ(Order::live.load(), 0);
            CHECK(w.expired());
            WeakPtr<Order> x = w;
            w.reset();
            CHECK(!x.lock());
        }
        CHECK_EQ(jh::free_count() - frees, jh::alloc_count() - allocs);
    }
}

TEST("MakeShared forwards its arguments, aligns the object and survives a throwing constructor") {
    auto p = MakeShared<std::unique_ptr<int>>(std::make_unique<int>(4));
    CHECK(static_cast<bool>(p));
    CHECK_EQ(**p, 4);
    struct alignas(64) Line {
        int x;
        explicit Line(int v) : x(v) {}
    };
    auto line = MakeShared<Line>(3);
    CHECK_EQ(reinterpret_cast<std::uintptr_t>(line.get()) % 64, 0);
    struct Throws {
        std::string s = std::string(100, 't');
        explicit Throws(int) { throw std::runtime_error("no"); }
    };
    CHECK_THROWS_AS(MakeShared<Throws>(1), std::runtime_error);
}

struct Node {
    static inline int live = 0;
    int id;
    SharedPtr<Node> next;
    WeakPtr<Node> prev;
    explicit Node(int i) : id(i) { ++live; }
    ~Node() { --live; }
};

TEST("assigning from something the old object owns") {
    SharedPtr<Node> head = MakeShared<Node>(0);
    CHECK(static_cast<bool>(head));
    SharedPtr<Node> tail = head;
    for (int i = 1; i < 6; ++i) {
        SharedPtr<Node> n = MakeShared<Node>(i);
        n->prev = tail;
        tail->next = n;
        tail = n;
    }
    CHECK_EQ(tail->prev.lock()->id, 4);
    tail.reset();
    CHECK_EQ(Node::live, 6);
    head = head->next;
    CHECK_EQ(head->id, 1);
    CHECK_EQ(Node::live, 5);
    CHECK(head->prev.expired());
    head = std::move(head->next);
    CHECK_EQ(head->id, 2);
    CHECK_EQ(Node::live, 4);
    head.reset();
    CHECK_EQ(Node::live, 0);
}

struct SelfAware {
    static inline bool resurrected = false;
    WeakPtr<SelfAware> self;
    ~SelfAware() { resurrected = static_cast<bool>(self.lock()); }
};

TEST("lock fails while the object is being destroyed") {
    SharedPtr<SelfAware> a = MakeShared<SelfAware>();
    CHECK(static_cast<bool>(a));
    a->self = a;
    a.reset();
    CHECK(!SelfAware::resurrected);
}

// Lets the threads of a round start together.
class Gate {
public:
    explicit Gate(int n) : n_(n) {}
    void wait() {
        const int round = round_.load();
        if (arrived_.fetch_add(1) + 1 == n_) {
            arrived_.store(0);
            round_.store(round + 1);
        } else {
            while (round_.load() == round) std::this_thread::yield();
        }
    }

private:
    const int n_;
    std::atomic<int> arrived_{0}, round_{0};
};

constexpr int kThreads = 4;

struct Shared {
    static inline std::atomic<int> destroyed{0};
    long slot[kThreads] = {};  // each thread writes its own slot, without synchronisation
    ~Shared() {
        long sum = 0;
        for (long s : slot) sum += s;
        CHECK_EQ(sum, 100 * kThreads);
        destroyed.fetch_add(1, std::memory_order_relaxed);
    }
};

THREAD_TEST("each owner's writes are visible to the destructor") {
    constexpr int kRounds = 300;
    for (int r = 0; r < kRounds; ++r) {
        SharedPtr<Shared> p = MakeShared<Shared>();
        CHECK(static_cast<bool>(p));
        std::vector<std::thread> threads;
        for (int t = 0; t < kThreads; ++t)
            threads.emplace_back([t, mine = p]() mutable {
                for (int i = 0; i < 100; ++i) {
                    SharedPtr<Shared> copy = mine;
                    ++copy->slot[t];
                }
                mine.reset();
            });
        p.reset();
        for (auto& t : threads) t.join();
        CHECK_EQ(Shared::destroyed.load(), r + 1);
    }
}

struct Canary {
    static inline std::atomic<int> destroyed{0};
    long value = 42;
    ~Canary() {
        value = 0;
        destroyed.fetch_add(1, std::memory_order_relaxed);
    }
};

THREAD_TEST("lock races with the last owner") {
    constexpr int kRounds = 5000, kLockers = 3;
    static SharedPtr<Canary> strong;
    static WeakPtr<Canary> weak[kLockers];
    static std::atomic<int> locked{0};
    Gate start(kLockers + 1), stop(kLockers + 1);
    std::vector<std::thread> lockers;
    for (int t = 0; t < kLockers; ++t)
        lockers.emplace_back([&, t] {
            for (int r = 0; r < kRounds; ++r) {
                start.wait();
                while (SharedPtr<Canary> p = weak[t].lock()) {
                    CHECK_EQ(p->value, 42);
                    locked.fetch_add(1, std::memory_order_relaxed);
                }
                CHECK(weak[t].expired());
                weak[t].reset();  // one of these frees the control block
                stop.wait();
            }
        });
    for (int r = 0; r < kRounds; ++r) {
        strong = MakeShared<Canary>();
        CHECK(static_cast<bool>(strong));
        for (auto& w : weak) w = strong;
        start.wait();
        for (int spin = 0; spin < r % 16; ++spin) jh::clobber();
        strong.reset();
        stop.wait();
        CHECK_EQ(Canary::destroyed.load(), r + 1);
    }
    for (auto& t : lockers) t.join();
}
