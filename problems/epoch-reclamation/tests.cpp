#include "solution.hpp"
#include "harness.hpp"
#include <thread>

struct Node {
    explicit Node(int v = 0) : a(v), b(v) { ++alive; }
    ~Node() { a = b = -1; --alive; }
    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;
    int a, b;
    static inline std::atomic<int> alive{0};
};

SAMPLE("an active reader delays the delete") {
    EpochDomain domain(2);
    CHECK_EQ(domain.epoch(), 0);
    domain.enter(0);
    domain.retire(1, new Node);
    CHECK_EQ(domain.pending(1), 1);
    CHECK_EQ(domain.collect(1), 0);
    CHECK_EQ(domain.epoch(), 1);
    CHECK_EQ(domain.collect(1), 0);
    CHECK_EQ(domain.epoch(), 1);
    CHECK_EQ(Node::alive.load(), 1);
    domain.exit(0);
    CHECK_EQ(domain.collect(1), 1);
    CHECK_EQ(domain.epoch(), 2);
    CHECK_EQ(domain.pending(1), 0);
    CHECK_EQ(Node::alive.load(), 0);
}

SAMPLE("with no readers, two steps are enough") {
    EpochDomain domain(1);
    domain.retire(0, new Node);
    CHECK_EQ(domain.collect(0), 0);
    CHECK_EQ(domain.collect(0), 1);
    CHECK_EQ(domain.collect(0), 0);
    CHECK_EQ(domain.epoch(), 3);
}

TEST("a stalled reader stops the epoch after one step") {
    {
        EpochDomain domain(3);
        for (int i = 0; i < 5; ++i) domain.collect(2);
        domain.enter(0);
        CHECK_EQ(domain.epoch(), 5);
        for (int i = 0; i < 50; ++i) {
            domain.retire(1, new Node);
            CHECK_EQ(domain.collect(1), 0);
        }
        CHECK_EQ(domain.epoch(), 6);
        CHECK_EQ(domain.pending(1), 50);
        domain.exit(0);
        // The first was retired in epoch 5, the others in epoch 6.
        CHECK_EQ(domain.collect(1), 1);
        CHECK_EQ(domain.collect(1), 49);
    }
    CHECK_EQ(Node::alive.load(), 0);
}

TEST("a reader that enters late, or re-enters, doesn't hold back old objects") {
    EpochDomain domain(2);
    domain.retire(1, new Node);
    domain.collect(1);
    domain.enter(0);  // announces epoch 1
    CHECK_EQ(domain.collect(1), 1);
    CHECK_EQ(domain.epoch(), 2);
    domain.retire(1, new Node);
    CHECK_EQ(domain.collect(1), 0);
    CHECK_EQ(domain.epoch(), 2);
    domain.exit(0);
    domain.enter(0);  // announces epoch 2
    CHECK_EQ(domain.collect(1), 0);
    CHECK_EQ(domain.epoch(), 3);
    domain.exit(0);
    domain.enter(0);
    CHECK_EQ(domain.collect(1), 1);
    domain.exit(0);
}

TEST("a thread's own active slot counts too") {
    EpochDomain domain(1);
    domain.enter(0);
    domain.retire(0, new Node);
    for (int i = 0; i < 5; ++i) CHECK_EQ(domain.collect(0), 0);
    CHECK_EQ(domain.epoch(), 1);
    domain.exit(0);
    CHECK_EQ(domain.collect(0), 1);
}

TEST("collect deletes only its own slot's objects") {
    EpochDomain domain(2);
    domain.retire(0, new Node);
    domain.retire(0, new Node);
    domain.retire(1, new Node);
    domain.collect(1);
    CHECK_EQ(domain.collect(1), 1);
    CHECK_EQ(Node::alive.load(), 2);
    CHECK_EQ(domain.pending(0), 2);
    CHECK_EQ(domain.collect(0), 2);
    CHECK_EQ(Node::alive.load(), 0);
}

TEST("objects of different types, and leftovers") {
    {
        EpochDomain domain(2);
        domain.retire(0, new std::string(100, 'x'));
        domain.retire(0, new std::vector<int>(100));
        domain.retire(0, new Node);
        domain.collect(0);
        CHECK_EQ(domain.collect(0), 3);
        domain.retire(0, new std::string(100, 'y'));
        domain.retire(1, new Node);
        domain.retire(1, new std::vector<std::string>(3, std::string(50, 'z')));
        CHECK_EQ(Node::alive.load(), 1);
    }
    CHECK_MSG(Node::alive == 0, "the destructor left an object behind");
}

THREAD_TEST("no reader sees a deleted object") {
    constexpr std::size_t kReaders = 3;
    {
        EpochDomain domain(kReaders + 1);
        std::atomic<Node*> shared{new Node(1)};
        std::atomic<bool> done{false};
        std::vector<std::thread> readers;
        for (std::size_t r = 0; r < kReaders; ++r)
            readers.emplace_back([&, r] {
                while (!done.load(std::memory_order_relaxed)) {
                    domain.enter(r);
                    const Node* first = shared.load();
                    const Node* second = shared.load();
                    CHECK_MSG(first->a > 0 && first->a == first->b, "a reader saw a deleted object");
                    CHECK_MSG(second->a >= first->a, "a reader saw a deleted object");
                    domain.exit(r);
                }
            });
        std::size_t deleted = 0;
        constexpr int kUpdates = 40'000;
        for (int i = 2; i <= kUpdates; ++i) {
            domain.retire(kReaders, shared.exchange(new Node(i)));
            deleted += domain.collect(kReaders);
        }
        done.store(true, std::memory_order_relaxed);
        for (auto& r : readers) r.join();
        deleted += domain.collect(kReaders);
        deleted += domain.collect(kReaders);
        CHECK_EQ(domain.pending(kReaders), 0);
        CHECK_EQ(deleted, kUpdates - 1);
        delete shared.load();
    }
    CHECK_EQ(Node::alive.load(), 0);
}

THREAD_TEST("several threads read, retire and collect at once") {
    constexpr std::size_t kThreads = 4;
    {
        EpochDomain domain(kThreads);
        std::atomic<Node*> shared{new Node(1)};
        std::vector<std::thread> threads;
        for (std::size_t t = 0; t < kThreads; ++t)
            threads.emplace_back([&, t] {
                for (int i = 1; i <= 10'000; ++i) {
                    domain.enter(t);
                    const Node* n = shared.load();
                    CHECK_MSG(n->a > 0 && n->a == n->b, "a reader saw a deleted object");
                    if (i % 4 == 0) domain.retire(t, shared.exchange(new Node(i)));
                    domain.exit(t);
                    if (i % 8 == 0) domain.collect(t);
                }
            });
        for (auto& t : threads) t.join();
        delete shared.load();
    }
    CHECK_EQ(Node::alive.load(), 0);
}
