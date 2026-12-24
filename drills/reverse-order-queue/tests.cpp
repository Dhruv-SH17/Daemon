#include "solution.hpp"
#include "harness.hpp"
#include <memory>
namespace {
// Nodes 0 to n - 1 in one block. The last one points at `back`, or at nothing if back is -1.
std::unique_ptr<Node[]> make(int n, int back = -1) {
    auto v = std::make_unique<Node[]>(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) v[i] = {i, i + 1 < n ? &v[i + 1] : back < 0 ? nullptr : &v[back]};
    return v;
}
}  // namespace

SAMPLE("three nodes") {
    auto v = make(3);
    Node* p = reverse(&v[0]);
    for (int want : {2, 1, 0}) {
        CHECK_MSG(p != nullptr, "the list ends too early");
        CHECK_EQ(p->id, want);
        p = p->next;
    }
    CHECK_MSG(p == nullptr, "the last node must point to null");
}

SAMPLE("an empty list and one node") {
    CHECK(reverse(nullptr) == nullptr);
    Node one{7, nullptr};
    CHECK(reverse(&one) == &one);
    CHECK(one.next == nullptr);
}

TEST("the same nodes are used, unchanged") {
    auto v = make(100);
    Node* p = reverse(&v[0]);
    for (int i = 99; i >= 0; --i) {
        CHECK_MSG(p == &v[i], "expected the original node " + std::to_string(i));
        CHECK_EQ(p->id, i);
        p = p->next;
    }
    CHECK(p == nullptr);
}

TEST("1,000,000 nodes") {
    auto v = make(1'000'000);
    Node* p = reverse(&v[0]);
    int count = 0;
    for (; p && count <= 1'000'000; p = p->next) ++count;
    CHECK_EQ(count, 1'000'000);
}
