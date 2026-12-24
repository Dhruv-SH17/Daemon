#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <list>
#include <memory>
#include <random>

struct Order : ListHook<> {
    int id;
    explicit Order(int i = 0) : id(i) {}
};
using List = IntrusiveList<Order>;

static std::vector<int> ids(List& l) {
    std::vector<int> out;
    for (Order& o : l) out.push_back(o.id);
    return out;
}
static std::vector<int> backwards(List& l) {
    std::vector<int> out;
    for (auto it = l.end(); it != l.begin();) out.push_back((--it)->id);
    return out;
}

SAMPLE("unlink from the middle") {
    Order a(1), b(2), c(3);
    List level;
    level.push_back(a);
    level.push_back(b);
    level.push_back(c);
    CHECK_EQ(level.count(), 3);
    b.unlink();
    CHECK_EQ(ids(level), (std::vector<int>{1, 3}));
    CHECK_EQ(backwards(level), (std::vector<int>{3, 1}));
    CHECK(!b.is_linked());
    CHECK(a.is_linked());
}

SAMPLE("an element that dies leaves its list") {
    Order a(1), c(3);
    List level;
    level.push_back(a);
    {
        Order b(2);
        level.push_back(b);
        level.push_back(c);
        CHECK_EQ(level.count(), 3);
    }
    CHECK_EQ(ids(level), (std::vector<int>{1, 3}));
}

SAMPLE("front, back and pop_front") {
    Order a(1), b(2);
    List l;
    CHECK(l.empty());
    l.push_back(a);
    l.push_front(b);
    CHECK(!l.empty());
    CHECK_EQ(l.front().id, 2);
    CHECK_EQ(l.back().id, 1);
    l.pop_front();
    CHECK(!b.is_linked());
    CHECK_EQ(l.front().id, 1);
    l.pop_front();
    CHECK(l.empty());
    CHECK(l.begin() == l.end());
}

TEST("the list unlinks its elements when it dies, or is cleared") {
    Order a(1), b(2);
    {
        List l;
        l.push_back(a);
        l.push_back(b);
        CHECK(a.is_linked());
    }
    CHECK(!a.is_linked());
    CHECK(!b.is_linked());
    List l;
    l.push_back(b);
    l.push_back(a);
    CHECK_EQ(ids(l), (std::vector<int>{2, 1}));
    l.clear();
    CHECK(l.empty());
    CHECK(!a.is_linked());
    l.push_back(a);
    CHECK_EQ(l.count(), 1);
}

TEST("unlinking twice is harmless") {
    Order a(1), b(2);
    List l;
    l.push_back(a);
    l.push_back(b);
    a.unlink();
    a.unlink();
    Order never(3);
    never.unlink();
    CHECK_EQ(ids(l), (std::vector<int>{2}));
}

TEST("copies aren't in the list") {
    Order a(1), b(2), c(3);
    List l;
    l.push_back(a);
    l.push_back(b);
    {
        Order copy = a;
        CHECK(a.is_linked());
        CHECK(!copy.is_linked());
        CHECK_EQ(copy.id, 1);
    }
    CHECK_EQ(ids(l), (std::vector<int>{1, 2}));
    a = c;  // a takes the id, and stays where it is
    CHECK_EQ(ids(l), (std::vector<int>{3, 2}));
    c = b;
    CHECK(!c.is_linked());
    CHECK_EQ(backwards(l), (std::vector<int>{2, 3}));
}

TEST("insert, erase and iterator_to") {
    Order a(1), b(2), c(3), d(4);
    List l;
    l.push_back(a);
    l.push_back(c);
    auto it = l.insert(List::iterator_to(c), b);
    CHECK_EQ(it->id, 2);
    l.insert(l.end(), d);
    CHECK_EQ(ids(l), (std::vector<int>{1, 2, 3, 4}));
    auto last = List::iterator_to(d);
    it = l.erase(it);
    CHECK_EQ(it->id, 3);
    CHECK(!b.is_linked());
    CHECK_EQ(last->id, 4);
    it = l.erase(last);
    CHECK(it == l.end());
    for (auto i = l.begin(); i != l.end();) i = l.erase(i);
    CHECK(l.empty());
}

TEST("splice") {
    Order o[6] = {Order(0), Order(1), Order(2), Order(3), Order(4), Order(5)};
    List a, b, c;
    for (int i = 0; i < 3; ++i) a.push_back(o[i]);
    for (int i = 3; i < 6; ++i) b.push_back(o[i]);
    a.splice_back(b);
    CHECK(b.empty());
    CHECK_EQ(ids(a), (std::vector<int>{0, 1, 2, 3, 4, 5}));
    CHECK_EQ(backwards(a), (std::vector<int>{5, 4, 3, 2, 1, 0}));
    a.splice_back(b);  // from an empty list
    CHECK_EQ(a.count(), 6);
    a.splice_back(a);
    CHECK_EQ(a.count(), 6);
    c.splice_back(a);  // into an empty list
    CHECK(a.empty());
    CHECK_EQ(c.count(), 6);
    o[4].unlink();
    a.push_back(o[4]);
    CHECK_EQ(ids(c), (std::vector<int>{0, 1, 2, 3, 5}));
    CHECK_EQ(ids(a), (std::vector<int>{4}));
}

struct ByPrice;
struct ByClient;
struct Dual : ListHook<ByPrice>, ListHook<ByClient> {
    int id = 0;
};

TEST("one object in two lists") {
    Dual x, y;
    x.id = 1;
    y.id = 2;
    IntrusiveList<Dual, ByPrice> price;
    IntrusiveList<Dual, ByClient> client;
    price.push_back(x);
    price.push_back(y);
    client.push_front(x);
    client.push_front(y);
    CHECK_EQ(price.front().id, 1);
    CHECK_EQ(client.front().id, 2);
    x.ListHook<ByPrice>::unlink();
    CHECK_EQ(price.count(), 1);
    CHECK_EQ(client.count(), 2);
    CHECK_EQ(client.back().id, 1);
}

TEST("iterator, sizes and allocations") {
    CHECK(std::bidirectional_iterator<List::iterator>);
    CHECK(sizeof(ListHook<>) <= 2 * sizeof(void*));
    CHECK(!std::is_copy_constructible_v<List>);
    CHECK(!std::is_move_constructible_v<List>);
    const auto before = jh::alloc_count();
    {
        Order o[100];
        List l, m;
        for (Order& x : o) l.push_back(x);
        m.splice_back(l);
        CHECK_EQ(m.count(), 100);
    }
    CHECK_EQ(jh::alloc_count() - before, 0);
}

TEST("random operations against std::list") {
    std::mt19937 rng(43);
    auto pool = std::make_unique<Order[]>(64);
    for (int i = 0; i < 64; ++i) pool[static_cast<std::size_t>(i)].id = i;
    List l[2];
    std::list<int> model[2];
    int where[64];
    std::fill(std::begin(where), std::end(where), -1);
    for (int step = 0; step < 20'000; ++step) {
        const int i = static_cast<int>(rng() % 64), k = static_cast<int>(rng() % 2);
        Order& o = pool[static_cast<std::size_t>(i)];
        if (rng() % 50 == 0) {
            l[k].splice_back(l[1 - k]);
            model[k].splice(model[k].end(), model[1 - k]);
            for (int& w : where) if (w == 1 - k) w = k;
        } else if (where[i] >= 0) {
            o.unlink();
            model[where[i]].remove(i);
            where[i] = -1;
        } else if (rng() % 2) {
            l[k].push_back(o);
            model[k].push_back(i);
            where[i] = k;
        } else {
            l[k].push_front(o);
            model[k].push_front(i);
            where[i] = k;
        }
        CHECK_EQ(o.is_linked(), where[i] >= 0);
        if (step % 20 == 0)
            for (int j = 0; j < 2; ++j) CHECK_EQ(ids(l[j]), std::vector<int>(model[j].begin(), model[j].end()));
    }
}
