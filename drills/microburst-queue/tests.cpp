#include "solution.hpp"
#include "harness.hpp"
#include <random>

static std::string text(const PortResult& r) {
    std::string s;
    for (const auto& d : r.departures) s += (d ? std::to_string(*d) : std::string("drop")) + " ";
    return s;
}
using V = std::vector<Arrival>;

SAMPLE("the example") {
    const PortResult r = simulate_port(V{{0, 1500}, {100, 1500}, {200, 64}, {1'200'000, 1000}}, 800, 3000);
    CHECK_EQ(text(r), std::string("1200000 2400000 drop 3200000 "));
    CHECK_EQ(r.peak_bytes, 3000u);
}

SAMPLE("an idle port starts each frame at once") {
    const PortResult r = simulate_port(V{{10, 100}, {5000, 100}, {9000, 100}}, 10, 100000);
    CHECK_EQ(text(r), std::string("1010 6000 10000 "));
    CHECK_EQ(r.peak_bytes, 100u);
}

TEST("nothing arrives") {
    const PortResult r = simulate_port({}, 800, 100);
    CHECK_EQ(r.departures.size(), 0u);
    CHECK_EQ(r.peak_bytes, 0u);
}

TEST("space is freed exactly at the departure") {
    CHECK_EQ(text(simulate_port(V{{0, 100}, {999, 100}}, 10, 100)), std::string("1000 drop "));
    CHECK_EQ(text(simulate_port(V{{0, 100}, {1000, 100}}, 10, 100)), std::string("1000 2000 "));
}

TEST("a frame larger than the buffer never fits") {
    CHECK_EQ(text(simulate_port(V{{0, 101}, {0, 100}}, 10, 100)), std::string("drop 1000 "));
}

TEST("a smaller frame can fit after a drop") {
    const PortResult r = simulate_port(V{{0, 60}, {0, 50}, {0, 40}, {0, 1}}, 10, 100);
    CHECK_EQ(text(r), std::string("600 drop 1000 drop "));
    CHECK_EQ(r.peak_bytes, 100u);
}

TEST("long quiet periods cost nothing") {
    V v;
    for (std::uint64_t i = 0; i < 100'000; ++i) v.push_back({i * 1'000'000'000'000, 1500});
    const PortResult r = simulate_port(v, 80, 1500);
    CHECK_EQ(*r.departures.back(), 99'999ull * 1'000'000'000'000 + 120'000);
}

TEST("a large burst drains in order") {
    V v(100'000, Arrival{7, 100});
    const PortResult r = simulate_port(v, 80, 5'000'000);
    CHECK_EQ(r.peak_bytes, 5'000'000u);
    CHECK_EQ(*r.departures[49'999], 7u + 50'000u * 8000u);
    CHECK(!r.departures[50'000]);
}

TEST("random bursts match a direct count of the bytes present") {
    std::mt19937 rng(14);
    for (int round = 0; round < 300; ++round) {
        V v;
        std::uint64_t t = 0;
        for (int i = 0; i < 60; ++i) v.push_back({t += rng() % 3 * (rng() % 400), 1 + static_cast<std::uint32_t>(rng() % 50)});
        const std::uint64_t speed = 1 + rng() % 8, size = 40 + rng() % 200;
        const PortResult r = simulate_port(v, speed, size);
        CHECK_EQ(r.departures.size(), v.size());
        std::uint64_t last = 0, peak = 0;
        std::vector<std::optional<std::uint64_t>> out;
        for (std::size_t i = 0; i < v.size(); ++i) {
            std::uint64_t present = 0;
            for (std::size_t j = 0; j < i; ++j) if (out[j] && *out[j] > v[i].time_ps) present += v[j].bytes;
            if (present + v[i].bytes > size) { out.push_back(std::nullopt); }
            else {
                last = std::max(last, v[i].time_ps) + v[i].bytes * speed;
                out.push_back(last);
                peak = std::max(peak, present + v[i].bytes);
            }
            CHECK_MSG(r.departures[i] == out[i], "wrong departure for frame " + std::to_string(i));
        }
        CHECK_EQ(r.peak_bytes, peak);
    }
}
