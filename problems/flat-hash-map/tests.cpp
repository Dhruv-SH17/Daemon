#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <limits>
#include <memory>
#include <random>
#include <unordered_map>
#include <vector>

namespace {
// These let the tests choose each id's home slot.
struct Identity { std::size_t operator()(std::uint64_t id) const { return static_cast<std::size_t>(id); } };
struct LowByte { std::size_t operator()(std::uint64_t id) const { return static_cast<std::size_t>(id & 0xff); } };

template <class M>
void expect(M& m, std::uint64_t id, int value) {
    const auto* p = m.find(id);
    CHECK_MSG(p != nullptr, "find(" + std::to_string(id) + ") returned nullptr for an id that is present");
    CHECK_EQ(*p, value);
}
}  // namespace

SAMPLE("insert, find and erase") {
    OrderMap<int> m;
    CHECK(m.insert(1001, 50));
    CHECK(m.insert(1002, 70));
    CHECK(!m.insert(1001, 99));
    expect(m, 1001, 50);
    CHECK_EQ(m.size(), 2);
    CHECK(m.erase(1001));
    CHECK(!m.erase(1001));
    CHECK(m.find(1001) == nullptr);
    expect(m, 1002, 70);
    CHECK_EQ(m.size(), 1);
}

SAMPLE("find returns a pointer you can write through") {
    OrderMap<int> m;
    m.insert(7, 100);
    int* qty = m.find(7);
    CHECK(qty != nullptr);
    *qty -= 40;
    const OrderMap<int>& c = m;
    expect(c, 7, 60);
}

SAMPLE("the capacity doubles when the map would pass half full") {
    OrderMap<int> m;
    CHECK_EQ(m.capacity(), 8);
    for (int i = 0; i < 4; ++i) m.insert(static_cast<std::uint64_t>(i), i);
    CHECK_EQ(m.capacity(), 8);
    CHECK(!m.insert(0, 0));  // already present, so no growth
    CHECK_EQ(m.capacity(), 8);
    m.insert(4, 4);
    CHECK_EQ(m.capacity(), 16);
    for (int i = 0; i < 5; ++i) expect(m, static_cast<std::uint64_t>(i), i);
}

TEST("an empty map") {
    OrderMap<int> m;
    CHECK_EQ(m.size(), 0);
    CHECK(m.find(0) == nullptr);
    CHECK(!m.erase(0));
}

TEST("every id is valid, including 0 and the maximum") {
    constexpr auto top = std::numeric_limits<std::uint64_t>::max();
    OrderMap<int> m;
    for (std::uint64_t id : {std::uint64_t{0}, top, top - 1}) CHECK(m.find(id) == nullptr);
    CHECK(m.insert(0, 1));
    CHECK(m.insert(top, 2));
    CHECK(m.insert(top - 1, 3));
    CHECK(!m.insert(0, 9));
    CHECK(!m.insert(top, 9));
    expect(m, 0, 1);
    expect(m, top, 2);
    expect(m, top - 1, 3);
    CHECK(m.erase(top));
    CHECK(m.erase(0));
    CHECK(m.find(0) == nullptr);
    CHECK(m.find(top) == nullptr);
    expect(m, top - 1, 3);
    CHECK_EQ(m.size(), 1);
}

TEST("the constructor reserves enough slots") {
    const std::pair<std::size_t, std::size_t> cases[] = {{0, 8}, {4, 8}, {5, 16}, {8, 16}, {9, 32}, {512, 1024}, {513, 2048}};
    for (const auto& [expected, cap] : cases) {
        OrderMap<int> m(expected);
        CHECK_EQ(m.capacity(), cap);
        for (std::size_t i = 0; i < expected; ++i) m.insert(i, 0);
        CHECK_EQ(m.capacity(), cap);
    }
}

TEST("erasing from the middle of a cluster keeps the rest findable") {
    for (std::uint64_t victim = 0; victim < 5; ++victim) {
        OrderMap<int, Identity> m(8);  // 16 slots
        for (std::uint64_t i = 0; i < 5; ++i) m.insert(2 + 16 * i, static_cast<int>(i));  // all have home slot 2
        CHECK(m.erase(2 + 16 * victim));
        for (std::uint64_t i = 0; i < 5; ++i) {
            if (i == victim) CHECK(m.find(2 + 16 * i) == nullptr);
            else expect(m, 2 + 16 * i, static_cast<int>(i));
        }
    }
}

TEST("entries already in their home slot stay put") {
    OrderMap<int, Identity> m;
    for (std::uint64_t id : {1, 2, 3, 9}) m.insert(id, static_cast<int>(id));  // 9 has home slot 1, and lands in slot 4
    CHECK(m.erase(1));
    for (int id : {2, 3, 9}) expect(m, static_cast<std::uint64_t>(id), id);
    CHECK(m.find(1) == nullptr);
}

TEST("clusters that wrap past the last slot") {
    OrderMap<int, Identity> m(8);  // 16 slots
    for (std::uint64_t id : {14, 15, 30, 31, 0}) m.insert(id, static_cast<int>(id));  // slots 14, 15, 0, 1, 2
    CHECK(m.erase(14));
    for (int id : {15, 30, 31, 0}) expect(m, static_cast<std::uint64_t>(id), id);
    CHECK(m.erase(15));
    for (int id : {30, 31, 0}) expect(m, static_cast<std::uint64_t>(id), id);
    CHECK(m.erase(30));
    for (int id : {31, 0}) expect(m, static_cast<std::uint64_t>(id), id);
}

TEST("random operations match std::unordered_map") {
    std::mt19937_64 rng(22);
    auto run = [&](auto m, std::uint64_t ids) {
        std::unordered_map<std::uint64_t, int> model;
        for (int step = 0; step < 60'000; ++step) {
            const std::uint64_t id = rng() % ids;
            switch (rng() % 3) {
            case 0: CHECK_EQ(m.insert(id, step), model.emplace(id, step).second); break;
            case 1: CHECK_EQ(m.erase(id), model.erase(id) == 1); break;
            default: {
                const auto it = model.find(id);
                if (it == model.end()) CHECK(m.find(id) == nullptr);
                else expect(m, id, it->second);
            }
            }
            CHECK_EQ(m.size(), model.size());
            CHECK_MSG(m.size() * 2 <= m.capacity(), "the map is more than half full");
        }
        for (const auto& [id, value] : model) expect(m, id, value);
    };
    run(OrderMap<int, Identity>{}, 12);
    run(OrderMap<int, Identity>{}, 100);
    run(OrderMap<int, LowByte>{}, 1024);
    run(OrderMap<int>{}, 2000);
}

TEST("steady insert and erase neither grows, allocates nor slows down") {
    constexpr std::uint64_t live = 700, total = 300'000;
    OrderMap<int> m(live + 1);
    const auto cap = m.capacity();
    for (std::uint64_t id = 0; id < live; ++id) m.insert(id, static_cast<int>(id));
    const auto before = jh::alloc_count();
    for (std::uint64_t id = live; id < total; ++id) {
        CHECK(m.insert(id, static_cast<int>(id)));
        CHECK(m.erase(id - live));
        CHECK(m.find(id - live) == nullptr);
    }
    CHECK_EQ(jh::alloc_count() - before, 0);
    CHECK_EQ(m.capacity(), cap);
    CHECK_EQ(m.size(), live);
}

TEST("move-only values, and erase releases them at once") {
    OrderMap<std::unique_ptr<int>> u;
    for (int i = 0; i < 100; ++i) CHECK(u.insert(static_cast<std::uint64_t>(i), std::make_unique<int>(i)));
    for (int i = 0; i < 100; i += 2) CHECK(u.erase(static_cast<std::uint64_t>(i)));
    for (int i = 1; i < 100; i += 2) CHECK_EQ(**u.find(static_cast<std::uint64_t>(i)), i);

    auto p = std::make_shared<int>(1);
    OrderMap<std::shared_ptr<int>, Identity> s;
    for (std::uint64_t i = 0; i < 4; ++i) s.insert(8 * i, p);
    CHECK_EQ(p.use_count(), 5);
    s.erase(8);
    CHECK_EQ(p.use_count(), 4);
    s.erase(24);
    CHECK_EQ(p.use_count(), 3);
}

namespace {
struct Order { std::int64_t price; std::int32_t qty; std::int32_t filled; };
constexpr std::size_t kLive = 300'000, kSteps = 500'000;

struct StdMap {
    std::unordered_map<std::uint64_t, Order> m;
    StdMap() { m.reserve(kLive); }
    const Order* find(std::uint64_t id) const {
        const auto it = m.find(id);
        return it == m.end() ? nullptr : &it->second;
    }
    bool insert(std::uint64_t id, Order o) { return m.emplace(id, o).second; }
    bool erase(std::uint64_t id) { return m.erase(id) == 1; }
};

// Each step looks up a live order, then replaces another with a new one.
template <class M>
struct OrderFlow {
    M m;
    std::vector<std::uint64_t> ids;
    std::uint64_t seq = 0, x = 88172645463325252ull;
    std::int64_t sum = 0;  // of the prices found, so the two maps can be compared

    std::uint64_t new_id() { return seq++ << 20 | 7; }  // a sequence number above a fixed venue code
    std::uint64_t& pick() {
        x ^= x << 13; x ^= x >> 7; x ^= x << 17;
        return ids[x % ids.size()];
    }

    explicit OrderFlow(M map) : m(std::move(map)) {
        while (ids.size() < kLive) {
            ids.push_back(new_id());
            m.insert(ids.back(), Order{1, 1, 0});
        }
        run();  // age the map, so that nodes are scattered as they would be later in the day
    }

    void run() {
        for (std::size_t i = 0; i < kSteps; ++i) {
            const Order* o = m.find(pick());
            CHECK_MSG(o != nullptr, "find returned nullptr for a live order");
            sum += o->price;
            std::uint64_t& id = pick();
            m.erase(id);
            id = new_id();
            m.insert(id, Order{static_cast<std::int64_t>(i), 1, 0});
        }
    }
};
}  // namespace

PERF_TEST("order flow with 300,000 live orders, against std::unordered_map") {
    OrderFlow<StdMap> std_flow{StdMap{}};
    OrderFlow<OrderMap<Order>> flow{OrderMap<Order>(kLive)};
    double base = 1e300, mine = 1e300;
    for (int round = 0; round < 8; ++round) {  // take turns, so other load on the machine affects both
        base = std::min(base, jh::best_ns(1, [&] { std_flow.run(); }) / (3.0 * kSteps));
        mine = std::min(mine, jh::best_ns(1, [&] { flow.run(); }) / (3.0 * kSteps));
    }
    CHECK_EQ(flow.sum, std_flow.sum);
    jh::metric("std::unordered_map", base, "ns/op");
    jh::metric("your map", mine, "ns/op");
    jh::metric("speed-up", base / mine, "x");
    CHECK_MSG(base / mine > 1.25, "less than 1.25x as fast as std::unordered_map");
}
