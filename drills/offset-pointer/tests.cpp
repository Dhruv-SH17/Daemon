#include "solution.hpp"
#include "harness.hpp"
#include <cstddef>
#include <sys/mman.h>

struct Node {
    int value;
    OffsetPtr<Node> next;
};
static_assert(sizeof(OffsetPtr<Node>) == 8);

struct Block {
    alignas(Node) std::byte bytes[4 * sizeof(Node)];
    Node* node(int i) { return reinterpret_cast<Node*>(bytes) + i; }
};

SAMPLE("links still work after the bytes move") {
    Block a, b;
    for (int i = 0; i < 4; ++i) ::new (a.node(i)) Node{i * 10, {}};
    a.node(0)->next = a.node(2);
    a.node(2)->next = a.node(1);  // backwards
    std::memcpy(b.bytes, a.bytes, sizeof a.bytes);
    CHECK(b.node(0)->next.get() == b.node(2));
    CHECK(b.node(2)->next.get() == b.node(1));
    CHECK_EQ(b.node(0)->next->next->value, 10);
    CHECK(!b.node(1)->next);
}

SAMPLE("a copy points to the same object") {
    int x = 5;
    OffsetPtr<int> p(&x);
    OffsetPtr<int> q(p);
    OffsetPtr<int> r;
    r = p;
    CHECK(q.get() == &x);
    CHECK(r.get() == &x);
    *r = 6;
    CHECK_EQ(x, 6);
}

TEST("null") {
    OffsetPtr<int> p;
    CHECK(!p);
    CHECK(p.get() == nullptr);
    OffsetPtr<int> q(p);
    CHECK(q.get() == nullptr);
    int x = 1;
    q = &x;
    CHECK(static_cast<bool>(q));
    q = nullptr;
    CHECK(!q);
    OffsetPtr<int> s(&x);
    s = p;
    CHECK(s.get() == nullptr);
}

struct Ring {
    OffsetPtr<Ring> next;  // at the same address as the Ring itself
    int value = 0;
};

TEST("pointing to itself isn't null") {
    Ring r;
    CHECK(!r.next);
    r.next = &r;
    CHECK(static_cast<bool>(r.next));
    CHECK(r.next.get() == &r);
    r.next = r.next;
    CHECK(r.next.get() == &r);
}

TEST("one block mapped at two addresses") {
    const int fd = ::memfd_create("block", MFD_CLOEXEC);
    CHECK_EQ(::ftruncate(fd, 4096), 0);
    auto* one = static_cast<Node*>(::mmap(nullptr, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
    auto* two = static_cast<Node*>(::mmap(nullptr, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
    CHECK(one != two);
    for (int i = 0; i < 100; ++i) ::new (one + i) Node{i, {}};
    for (int i = 0; i < 99; ++i) one[i].next = one + i + 1;
    int sum = 0;
    for (Node* n = two; n; n = n->next.get()) {
        CHECK_MSG(n >= two && n < two + 100, "a link left the second mapping");
        sum += n->value;
    }
    CHECK_EQ(sum, 4950);
    two[0].next = two + 50;
    CHECK(one[0].next.get() == one + 50);
    ::munmap(one, 4096);
    ::munmap(two, 4096);
    ::close(fd);
}
