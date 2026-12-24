#include "solution.hpp"
#include "harness.hpp"
#include <map>

namespace {
std::vector<std::string> keys(int n) {
    std::vector<std::string> k;
    for (int i = 0; i < n; ++i) k.push_back("SYM" + std::to_string(i));
    return k;
}
std::vector<std::string> owners(const HashRing& r, const std::vector<std::string>& ks) {
    std::vector<std::string> o;
    for (const auto& k : ks) o.push_back(r.owner(k));
    return o;
}
std::string name(int i) { return "engine-" + std::to_string(i); }
}  // namespace

SAMPLE("two servers, then one") {
    HashRing ring;
    ring.add("engine-1");
    ring.add("engine-2");
    const std::string o = ring.owner("AAPL");
    CHECK(o == "engine-1" || o == "engine-2");
    CHECK_EQ(ring.owner("AAPL"), o);
    ring.remove("engine-1");
    CHECK_EQ(ring.owner("AAPL"), std::string("engine-2"));
}

TEST("no servers") {
    HashRing ring;
    CHECK_THROWS_AS(ring.owner("AAPL"), std::runtime_error);
    ring.add("a");
    ring.remove("a");
    CHECK_THROWS_AS(ring.owner("AAPL"), std::runtime_error);
}

TEST("adding a server moves keys only to it") {
    const auto ks = keys(5000);
    HashRing ring;
    for (int i = 1; i <= 4; ++i) ring.add(name(i));
    const auto before = owners(ring, ks);
    ring.add(name(5));
    const auto after = owners(ring, ks);
    int moved = 0;
    for (std::size_t i = 0; i < ks.size(); ++i) {
        if (before[i] == after[i]) continue;
        ++moved;
        CHECK_MSG(after[i] == name(5), ks[i] + " moved from " + before[i] + " to " + after[i] + ", but only engine-5 is new");
    }
    CHECK(moved > 0);
}

TEST("removing a server moves only its keys, and adding it back restores them") {
    const auto ks = keys(5000);
    HashRing ring;
    for (int i = 1; i <= 5; ++i) ring.add(name(i));
    const auto before = owners(ring, ks);
    ring.remove(name(2));
    const auto after = owners(ring, ks);
    for (std::size_t i = 0; i < ks.size(); ++i) {
        CHECK(after[i] != name(2));
        if (before[i] != name(2)) CHECK_MSG(after[i] == before[i], ks[i] + " moved, but its server is still there");
    }
    ring.add(name(2));
    CHECK(owners(ring, ks) == before);
}

TEST("the order of adding doesn't matter, and repeats do nothing") {
    const auto ks = keys(2000);
    HashRing a, b;
    for (int i = 1; i <= 6; ++i) a.add(name(i));
    for (int i = 6; i >= 1; --i) b.add(name(i));
    b.add(name(3));
    b.remove("engine-99");
    CHECK(owners(a, ks) == owners(b, ks));
    b.remove(name(3));
    a.remove(name(3));
    CHECK(owners(a, ks) == owners(b, ks));
}

TEST("load is spread fairly") {
    const auto ks = keys(20000);
    for (int servers : {2, 5, 8}) {
        HashRing ring;
        for (int i = 1; i <= servers; ++i) ring.add(name(i));
        std::map<std::string, int> count;
        for (const auto& o : owners(ring, ks)) ++count[o];
        const int fair = 20000 / servers;
        for (int i = 1; i <= servers; ++i) {
            const int c = count[name(i)];
            CHECK_MSG(c * 2 >= fair && c <= fair * 2, name(i) + " has " + std::to_string(c) + " keys, and a fair share is " + std::to_string(fair));
        }
    }
}
