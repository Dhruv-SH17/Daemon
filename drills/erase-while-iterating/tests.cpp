#include "solution.hpp"
#include "harness.hpp"

static std::vector<int> ids(const std::vector<Order>& v) {
    std::vector<int> out;
    for (const Order& o : v) out.push_back(o.id);
    return out;
}
static std::vector<int> ids(const std::map<int, Order>& m) {
    std::vector<int> out;
    for (const auto& [id, o] : m) out.push_back(id);
    return out;
}

SAMPLE("vector with neighbouring matches") {
    std::vector<Order> v{{1, 7}, {2, 7}, {3, 8}, {4, 7}};
    CHECK_EQ(cancel_client(v, 7), 3);
    CHECK_EQ(ids(v), (std::vector<int>{3}));
}

SAMPLE("map") {
    std::map<int, Order> m{{1, {1, 7}}, {2, {2, 7}}, {3, {3, 8}}, {4, {4, 7}}};
    CHECK_EQ(cancel_client(m, 7), 3);
    CHECK_EQ(ids(m), (std::vector<int>{3}));
}

TEST("nothing to remove, everything to remove, and empty") {
    std::vector<Order> v{{1, 7}, {2, 7}}, none;
    std::map<int, Order> m{{1, {1, 7}}, {2, {2, 7}}}, empty;
    CHECK_EQ(cancel_client(v, 9), 0);
    CHECK_EQ(cancel_client(m, 9), 0);
    CHECK_EQ(v.size(), 2);
    CHECK_EQ(m.size(), 2);
    CHECK_EQ(cancel_client(v, 7), 2);
    CHECK_EQ(cancel_client(m, 7), 2);
    CHECK(v.empty());
    CHECK(m.empty());
    CHECK_EQ(cancel_client(none, 7), 0);
    CHECK_EQ(cancel_client(empty, 7), 0);
}

TEST("survivors keep their order") {
    std::vector<Order> v;
    std::map<int, Order> m;
    std::vector<int> want;
    for (int i = 0; i < 1000; ++i) {
        const int client = (i * 7919) % 5;
        v.push_back({i, client});
        m[i] = {i, client};
        if (client != 2) want.push_back(i);
    }
    CHECK_EQ(cancel_client(v, 2), 1000 - want.size());
    CHECK_EQ(cancel_client(m, 2), 1000 - want.size());
    CHECK_EQ(ids(v), want);
    CHECK_EQ(ids(m), want);
}

TEST("1,000,000 orders in a vector") {
    std::vector<Order> v;
    for (int i = 0; i < 1'000'000; ++i) v.push_back({i, i % 2});
    CHECK_EQ(cancel_client(v, 0), 500'000);
    CHECK_EQ(v.size(), 500'000);
    CHECK_EQ(v[0].id, 1);
}
