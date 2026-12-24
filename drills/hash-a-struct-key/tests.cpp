#include "solution.hpp"
#include "harness.hpp"
#include <unordered_map>

SAMPLE("works as a map key") {
    std::unordered_map<PositionKey, long> positions;
    positions[{7, 1001}] += 50;
    positions[{1001, 7}] += 20;
    positions[{7, 1001}] += 1;
    CHECK_EQ(positions.size(), 2);
    CHECK_EQ(positions.at({7, 1001}), 51);
    CHECK_EQ(positions.at({1001, 7}), 20);
}

SAMPLE("equality uses both fields") {
    CHECK((PositionKey{1, 2} == PositionKey{1, 2}));
    CHECK(!(PositionKey{1, 2} == PositionKey{1, 3}));
    CHECK(!(PositionKey{1, 2} == PositionKey{3, 2}));
    CHECK_EQ(std::hash<PositionKey>{}({1, 2}), std::hash<PositionKey>{}({1, 2}));
}

TEST("few keys share a full hash") {
    std::vector<std::size_t> hashes;
    for (std::uint32_t a = 0; a < 200; ++a)
        for (std::uint32_t i = 0; i < 200; ++i) hashes.push_back(std::hash<PositionKey>{}({a, i}));
    std::sort(hashes.begin(), hashes.end());
    int repeats = 0;
    for (std::size_t i = 1; i < hashes.size(); ++i) repeats += hashes[i] == hashes[i - 1];
    CHECK_MSG(repeats <= 5, std::to_string(repeats) + " of 40,000 keys repeat another key's hash");
}

static void check_buckets(std::uint32_t account_step, std::uint32_t instrument_step) {
    std::vector<int> buckets(65536);
    for (std::uint32_t a = 0; a < 256; ++a)
        for (std::uint32_t i = 0; i < 256; ++i)
            ++buckets[std::hash<PositionKey>{}({a * account_step, i * instrument_step}) % 65536];
    const int worst = *std::max_element(buckets.begin(), buckets.end());
    CHECK_MSG(worst <= 16, "one bucket of 65,536 holds " + std::to_string(worst) + " keys");
}

TEST("low bits, sequential ids") { check_buckets(1, 1); }
TEST("low bits, account ids that are multiples of 1024") { check_buckets(1024, 1); }
TEST("low bits, instrument ids that are multiples of 1024") { check_buckets(1, 1024); }
TEST("low bits, both ids multiples of 1024") { check_buckets(1024, 1024); }
