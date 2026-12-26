#include "solution.hpp"
#define JH_COUNT_ALLOCS
#include "harness.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <string>
#include <vector>
#include <random>

namespace {
using Tickets = std::vector<std::uint64_t>;

// The number of times that the most common value appears.
std::size_t most_common(Tickets values) {
    std::sort(values.begin(), values.end());
    std::size_t best = 0, run = 0;
    for (std::size_t i = 0; i < values.size(); ++i) {
        run = i && values[i] == values[i - 1] ? run + 1 : 1;
        best = std::max(best, run);
    }
    return best;
}

std::uint64_t gap(std::uint64_t from, std::uint64_t to, std::uint64_t n) { return to >= from ? to - from : n - (from - to); }

// Very loose: a real shuffle misses these limits by a mile. `t` is 1,000 tickets drawn in a row.
void check_no_pattern(const Tickets& t, std::uint64_t n) {
    CHECK_EQ(t.size(), 1000);
    std::size_t low = 0, up = 0;
    Tickets gaps;
    for (std::size_t i = 0; i < t.size(); ++i) {
        low += t[i] < n / 2;
        if (i) up += t[i] > t[i - 1], gaps.push_back(gap(t[i - 1], t[i], n));
    }
    CHECK_MSG(most_common(gaps) <= 50, "of 999 gaps between one ticket and the next, " + std::to_string(most_common(gaps)) + " are the same");
    CHECK_MSG(low >= 350 && low <= 650, "of 1,000 tickets in a row, " + std::to_string(low) + " are in the lower half of the roll");
    CHECK_MSG(up >= 350 && up <= 650, "of 999 tickets, " + std::to_string(up) + " are higher than the one before");
}

// `a` and `b` are the same draws with different seeds.
void check_unrelated(const Tickets& a, const Tickets& b, std::uint64_t n, std::uint64_t seed_a, std::uint64_t seed_b) {
    CHECK_EQ(a.size(), b.size());
    const std::string where = "on a roll of " + std::to_string(n) + ", seeds " + std::to_string(seed_a) + " and " + std::to_string(seed_b) + " gave ";
    Tickets gaps;
    for (std::size_t i = 0; i < a.size(); ++i) gaps.push_back(gap(a[i], b[i], n));
    CHECK_MSG(static_cast<std::size_t>(std::count(gaps.begin(), gaps.end(), 0)) <= a.size() / 20, where + "almost the same order");
    CHECK_MSG(most_common(gaps) <= a.size() / 20, where + "the same order, moved along by a fixed amount");
}

Tickets draws(const TicketMachine& machine, std::uint64_t from, std::uint64_t count) {
    Tickets out;
    for (std::uint64_t i = from; i < from + count; ++i) out.push_back(machine.ticket(i));
    return out;
}

void check_whole_roll(std::uint64_t n, std::uint64_t seed) {
    const TicketMachine machine(n, seed);
    std::vector<bool> seen(n);
    for (std::uint64_t i = 0; i < n; ++i) {
        const std::uint64_t ticket = machine.ticket(i);
        CHECK_MSG(ticket < n, "ticket " + std::to_string(ticket) + " isn't on a roll of " + std::to_string(n));
        CHECK_MSG(!seen[ticket], "a roll of " + std::to_string(n) + " gave ticket " + std::to_string(ticket) + " twice");
        seen[ticket] = true;
        const std::uint64_t back = machine.draw_of(ticket);
        CHECK_MSG(back == i, "on a roll of " + std::to_string(n) + ", draw " + std::to_string(i) + " gave ticket " + std::to_string(ticket) + ", but draw_of says " + std::to_string(back));
    }
}

constexpr std::uint64_t sizes[] = {10'000, 65'536, 1'000'000, 1'000'000'000'000, std::uint64_t{1} << 62, (std::uint64_t{1} << 61) + 1};
}

SAMPLE("a roll of 5") {
    for (std::uint64_t seed = 0; seed < 10; ++seed) check_whole_roll(5, seed);
}

SAMPLE("three machines share a roll") {
    const TicketMachine a(10, 42), b(10, 42), c(10, 42);
    const TicketMachine* machines[] = {&a, &b, &c};
    std::vector<int> times(10);
    for (int m = 2; m >= 0; --m)
        for (std::uint64_t i = static_cast<std::uint64_t>(m); i < 10; i += 3) {
            const std::uint64_t ticket = machines[m]->ticket(i);
            CHECK(ticket < 10);
            ++times[ticket];
        }
    CHECK_EQ(times, std::vector<int>(10, 1));
}

SAMPLE("a machine that restarts carries on") {
    constexpr std::uint64_t n = 1'000'000'000'000;
    const Tickets before = draws(TicketMachine(n, 6), 500'000'000'000, 1000);
    CHECK_EQ(draws(TicketMachine(n, 6), 500'000'000'000, 1000), before);
}

TEST("every ticket once, and back again, for many sizes") {
    { const TicketMachine empty(0, 1); }
    for (std::uint64_t n = 1; n <= 300; ++n)
        for (std::uint64_t seed : {std::uint64_t{0}, std::uint64_t{1}, n * 31 + 5}) check_whole_roll(n, seed);
    for (std::uint64_t n : {1023, 1024, 1025, 4095, 4096, 4097, 65'535, 65'536, 65'537}) check_whole_roll(n, 9);
}

TEST("back and forth on huge rolls") {
    std::mt19937_64 rng(12);
    for (std::uint64_t n : sizes) {
        const TicketMachine machine(n, 77);
        const auto check_both = [&](std::uint64_t x) {
            const std::uint64_t ticket = machine.ticket(x), draw = machine.draw_of(x);
            CHECK(ticket < n && draw < n);
            CHECK_EQ(machine.draw_of(ticket), x);
            CHECK_EQ(machine.ticket(draw), x);
        };
        check_both(0);
        check_both(n - 1);
        for (int i = 0; i < 5000; ++i) check_both(rng() % n);
    }
}

TEST("the order has no simple pattern") {
    for (std::uint64_t n : sizes)
        for (std::uint64_t seed : {0, 1, 2, 12345}) {
            const TicketMachine machine(n, seed);
            for (std::uint64_t from : {std::uint64_t{0}, n / 2 - 500, n - 1000}) check_no_pattern(draws(machine, from, 1000), n);
        }
}

TEST("different seeds give unrelated orders") {
    for (std::uint64_t n : sizes) {
        const Tickets first = draws(TicketMachine(n, 0), 0, 1000);
        for (std::uint64_t seed : {std::uint64_t{1}, std::uint64_t{2}, std::uint64_t{1} << 40, ~std::uint64_t{0}})
            check_unrelated(first, draws(TicketMachine(n, seed), 0, 1000), n, 0, seed);
    }
}

TEST("no memory is allocated, and the object is small") {
    CHECK_MSG(sizeof(TicketMachine) <= 256, "the object takes " + std::to_string(sizeof(TicketMachine)) + " bytes");
    const std::size_t before = jh::alloc_count();
    std::uint64_t sum = 0;
    for (std::uint64_t n : {std::uint64_t{0}, std::uint64_t{7}, std::uint64_t{1'000'000'000'000}}) {
        const TicketMachine machine(n, 3);
        for (std::uint64_t i = 0; i < std::min<std::uint64_t>(n, 1000); ++i) sum += machine.draw_of(i) + machine.ticket(i);
    }
    jh::do_not_optimize(sum);
    CHECK_MSG(jh::alloc_count() == before, "memory was allocated " + std::to_string(jh::alloc_count() - before) + " times");
}
