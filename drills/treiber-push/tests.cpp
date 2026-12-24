#include "solution.hpp"
#include "harness.hpp"
#include <thread>

static std::vector<int> values(const std::atomic<Node*>& head) {
    std::vector<int> out;
    for (Node* n = head.load(std::memory_order_acquire); n && out.size() < 100; n = n->next) out.push_back(n->value);
    return out;
}

SAMPLE("the last push is at the head") {
    std::atomic<Node*> head{nullptr};
    Node a{1}, b{2};
    push(head, &a);
    push(head, &b);
    CHECK_EQ(values(head), (std::vector<int>{2, 1}));
}

TEST("a chain keeps its order") {
    std::atomic<Node*> head{nullptr};
    Node a{1}, b{2}, c{3}, d{4}, e{5};
    b.next = &c;
    c.next = &d;
    push(head, &a);
    push_chain(head, &b, &d);
    push_chain(head, &e, &e);
    CHECK_EQ(values(head), (std::vector<int>{5, 2, 3, 4, 1}));
}

TEST("an old next pointer is overwritten") {
    std::atomic<Node*> head{nullptr};
    Node a{1}, b{2};
    a.next = &b;
    push(head, &a);
    CHECK_EQ(values(head), (std::vector<int>{1}));
}

THREAD_TEST("no node is lost, and chains stay whole") {
    constexpr int kThreads = 4, kEach = 30'000;
    std::atomic<Node*> head{nullptr};
    std::vector<std::vector<Node>> nodes(kThreads);
    std::atomic<bool> done{false};
    std::thread reader([&] {  // follows the list while it grows
        while (!done.load(std::memory_order_relaxed)) {
            int n = 0;
            for (Node* p = head.load(std::memory_order_acquire); p && n < 50; p = p->next, ++n) CHECK(p->value > 0);
        }
    });
    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t) {
        nodes[static_cast<std::size_t>(t)].resize(kEach);
        threads.emplace_back([&, t] {
            auto& mine = nodes[static_cast<std::size_t>(t)];
            for (int i = 0; i < kEach; ++i) mine[static_cast<std::size_t>(i)].value = t * kEach + i + 1;
            for (std::size_t i = 0; i < kEach; i += 3) {
                push(head, &mine[i]);
                mine[i + 1].next = &mine[i + 2];
                push_chain(head, &mine[i + 1], &mine[i + 2]);
            }
        });
    }
    for (auto& t : threads) t.join();
    done.store(true, std::memory_order_relaxed);
    reader.join();
    int count = 0;
    for (Node* p = head.load(); p; p = p->next) {
        ++count;
        if (p->value % 3 == 2) CHECK_MSG(p->next && p->next->value == p->value + 1, "a chain was split");
    }
    CHECK_EQ(count, kThreads * kEach);
}
