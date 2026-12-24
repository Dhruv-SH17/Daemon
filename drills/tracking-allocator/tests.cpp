#include "solution.hpp"
#include "harness.hpp"
#include <list>
#include <map>
#include <new>

template <class T> using TVec = std::vector<T, TrackingAllocator<T>>;

SAMPLE("a vector's memory is counted") {
    Usage u;
    {
        TVec<int> v(TrackingAllocator<int>{u});
        CHECK_EQ(u.live_bytes, 0);
        v.reserve(10);
        CHECK_EQ(u.live_bytes, 40);
        CHECK_EQ(u.allocations, 1);
    }
    CHECK_EQ(u.live_bytes, 0);
    CHECK_EQ(u.peak_bytes, 40);
}

SAMPLE("growing counts both arrays at the peak") {
    Usage u;
    TVec<double> v(TrackingAllocator<double>{u});
    v.reserve(4);
    v.reserve(8);
    CHECK_EQ(u.live_bytes, 64);
    CHECK_EQ(u.peak_bytes, 96);
    CHECK_EQ(u.allocations, 2);
}

TEST("maps and lists allocate nodes") {
    Usage u;
    {
        using Alloc = TrackingAllocator<std::pair<const int, double>>;
        std::map<int, double, std::less<int>, Alloc> m(Alloc{u});
        for (int i = 0; i < 100; ++i) m[i] = i;
        CHECK_EQ(u.allocations, 100);
        CHECK(u.live_bytes >= 100 * sizeof(std::pair<const int, double>));
        m.erase(50);
        std::list<int, TrackingAllocator<int>> l(TrackingAllocator<int>{u});
        l.push_back(1);
        CHECK_EQ(u.allocations, 101);
    }
    CHECK_EQ(u.live_bytes, 0);
}

TEST("equality follows the record") {
    Usage a, b;
    CHECK(TrackingAllocator<int>(a) == TrackingAllocator<int>(a));
    CHECK(TrackingAllocator<int>(a) == TrackingAllocator<double>(a));
    CHECK(!(TrackingAllocator<int>(a) == TrackingAllocator<int>(b)));
    CHECK(!(TrackingAllocator<int>(a) == TrackingAllocator<double>(b)));
}

TEST("moving between containers with different records") {
    Usage a, b;
    {
        TVec<int> from(TrackingAllocator<int>{a}), to(TrackingAllocator<int>{b});
        from.assign({1, 2, 3});
        to = std::move(from);
        CHECK_EQ(to.size(), 3);
        CHECK_EQ(to[2], 3);
    }
    CHECK_EQ(a.live_bytes, 0);
    CHECK_EQ(b.live_bytes, 0);
    CHECK(b.peak_bytes >= 12);
}

TEST("a failed allocation isn't counted") {
    Usage u;
    TrackingAllocator<int> alloc(u);
    CHECK_THROWS_AS(alloc.allocate(std::size_t(-1) / 2), std::bad_alloc);
    CHECK_EQ(u.live_bytes, 0);
    CHECK_EQ(u.peak_bytes, 0);
    CHECK_EQ(u.allocations, 0);
}
