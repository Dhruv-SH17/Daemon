#include "solution.hpp"
#include "harness.hpp"
#include <thread>

SAMPLE("a stale swing fails although the pointer is back") {
    std::atomic<std::uint64_t> head{0};
    Node a, b;
    push(head, &a);
    const std::uint64_t old = head.load();
    CHECK(pop(head) == &a);
    push(head, &a);
    CHECK(pointer(head.load()) == &a);
    CHECK_MSG(!swing(head, old, &b), "a stale swing succeeded");
    CHECK(pointer(head.load()) == &a);
    CHECK_EQ(version(head.load()), 3);
}

SAMPLE("last in, first out") {
    std::atomic<std::uint64_t> head{0};
    CHECK(pop(head) == nullptr);
    Node a, b;
    push(head, &a);
    push(head, &b);
    CHECK(pop(head) == &b);
    CHECK(pop(head) == &a);
    CHECK(pop(head) == nullptr);
}

TEST("pack and unpack, for every version") {
    Node a;
    for (Node* p : {static_cast<Node*>(nullptr), &a})
        for (unsigned v = 0; v <= 0xffff; ++v) {
            const std::uint64_t w = pack(p, static_cast<std::uint16_t>(v));
            CHECK(pointer(w) == p);
            CHECK_EQ(version(w), v);
        }
    CHECK_EQ(pack(&a, 0), reinterpret_cast<std::uint64_t>(&a));
}

TEST("the version wraps without touching the pointer") {
    Node a, b;
    std::atomic<std::uint64_t> head{pack(&a, 0xffff)};
    CHECK(swing(head, head.load(), &b));
    CHECK(pointer(head.load()) == &b);
    CHECK_EQ(version(head.load()), 0);
}

THREAD_TEST("no node is ever owned by two threads") {
    constexpr int kNodes = 4, kThreads = 4;
    std::atomic<std::uint64_t> head{0};
    Node nodes[kNodes];
    for (Node& n : nodes) push(head, &n);
    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t)
        threads.emplace_back([&, t] {
            for (int i = 0; i < 30'000; ++i) {
                Node* a = pop(head);
                Node* b = pop(head);
                for (Node* n : {a, b}) {
                    if (!n) continue;
                    n->value = t + 1;  // a plain write, so two owners would race
                }
                for (Node* n : {a, b}) {
                    if (!n) continue;
                    CHECK_MSG(n->value == t + 1, "two threads own the same node");
                    push(head, n);
                }
            }
        });
    for (auto& t : threads) t.join();
    int count = 0;
    while (pop(head)) CHECK_MSG(++count <= kNodes, "the list has a cycle");
    CHECK_EQ(count, kNodes);
}
