#include "solution.hpp"
#include "harness.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <string>
#include <vector>

#if defined(__SANITIZE_ADDRESS__)
extern "C" std::size_t __sanitizer_get_current_allocated_bytes();
// Stops a solution that writes out the whole roll before it can use up the computer's memory.
extern "C" const char* __asan_default_options() { return "max_allocation_size_mb=1024"; }
#endif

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

Tickets draw(TicketMachine& machine, std::uint64_t count) {
    Tickets out;
    for (std::uint64_t i = 0; i < count; ++i) {
        const std::optional<std::uint64_t> ticket = machine.next();
        CHECK_MSG(ticket.has_value(), "ran out after " + std::to_string(i) + " tickets");
        out.push_back(*ticket);
    }
    return out;
}

void check_whole_roll(std::uint64_t n, std::uint64_t seed) {
    TicketMachine machine(n, seed);
    std::vector<bool> seen(n);
    for (std::uint64_t i = 0; i < n; ++i) {
        const std::optional<std::uint64_t> ticket = machine.next();
        CHECK_MSG(ticket.has_value(), "a roll of " + std::to_string(n) + " ran out after " + std::to_string(i) + " tickets");
        CHECK_MSG(*ticket < n, "ticket " + std::to_string(*ticket) + " isn't on a roll of " + std::to_string(n));
        CHECK_MSG(!seen[*ticket], "a roll of " + std::to_string(n) + " gave ticket " + std::to_string(*ticket) + " twice");
        seen[*ticket] = true;
    }
    for (int i = 0; i < 3; ++i) CHECK_MSG(!machine.next(), "still handing out tickets after the last one");
}
}

SAMPLE("a roll of 5") {
    for (std::uint64_t seed = 0; seed < 10; ++seed) check_whole_roll(5, seed);
}

SAMPLE("an empty roll, and a roll of 1") {
    check_whole_roll(0, 7);
    check_whole_roll(1, 7);
}

SAMPLE("the seed decides the order") {
    TicketMachine a(100'000, 1), b(100'000, 1), c(100'000, 2);
    const Tickets first = draw(a, 1000);
    CHECK_EQ(first, draw(b, 1000));
    check_unrelated(first, draw(c, 1000), 100'000, 1, 2);
}

TEST("every ticket once, for many sizes") {
    for (std::uint64_t n = 0; n <= 300; ++n) check_whole_roll(n, n * 31 + 5);
    for (std::uint64_t n : {1023, 1024, 1025, 65'535, 65'536, 65'537}) check_whole_roll(n, 9);
}

TEST("a million tickets") { check_whole_roll(1'000'000, 3); }

TEST("the order has no simple pattern") {
    for (std::uint64_t n : {10'000, 65'536, 1'000'000})
        for (std::uint64_t seed : {0, 1, 2, 12345}) {
            TicketMachine machine(n, seed);
            check_no_pattern(draw(machine, 1000), n);
        }
}

TEST("different seeds give unrelated orders") {
    for (std::uint64_t n : {10'000, 65'536, 1'000'000}) {
        TicketMachine base(n, 0);
        const Tickets first = draw(base, 1000);
        for (std::uint64_t seed : {std::uint64_t{1}, std::uint64_t{2}, std::uint64_t{1} << 40, ~std::uint64_t{0}}) {
            TicketMachine other(n, seed);
            check_unrelated(first, draw(other, 1000), n, 0, seed);
        }
    }
}

PERF_TEST("the last tickets are as quick as the first") {
    constexpr std::uint64_t n = 1'000'000;
    double first = 1e300, last = 1e300;
    for (int round = 0; round < 3; ++round) {
        TicketMachine machine(n, 5);
        const auto thousand = [&] { return jh::best_ns(1, [&] { for (int i = 0; i < 1000; ++i) jh::do_not_optimize(machine.next()); }) / 1000; };
        first = std::min(first, thousand());
        for (std::uint64_t i = 2000; i < n; ++i) jh::do_not_optimize(machine.next());
        last = std::min(last, thousand());
    }
    jh::metric("each of the first 1,000 tickets", first, "ns");
    jh::metric("each of the last 1,000 tickets", last, "ns");
    CHECK_MSG(last < first * 50 + 2000, "the last tickets of a roll take far longer than the first");
}

SAMPLE("a million million tickets") {
    constexpr std::uint64_t n = 1'000'000'000'000;
    TicketMachine machine(n, 1);
    Tickets t = draw(machine, 1000);
    check_no_pattern(t, n);
    for (std::uint64_t ticket : t) CHECK(ticket < n);
    std::sort(t.begin(), t.end());
    CHECK_MSG(std::adjacent_find(t.begin(), t.end()) == t.end(), "gave the same ticket twice");
}

TEST("20,000 tickets from huge rolls are all different") {
    for (std::uint64_t n : {std::uint64_t{1'000'000'000'000}, std::uint64_t{999'999'999'989}, std::uint64_t{5'000'000}}) {
        TicketMachine a(n, 8), b(n, 8), c(n, 9);
        Tickets t = draw(a, 20'000);
        CHECK(t == draw(b, 20'000));
        check_unrelated(t, draw(c, 20'000), n, 8, 9);
        std::sort(t.begin(), t.end());
        CHECK(t.back() < n);
        CHECK_MSG(std::adjacent_find(t.begin(), t.end()) == t.end(), "gave the same ticket twice");
    }
}

TEST("memory follows the draws") {
#if defined(__SANITIZE_ADDRESS__)
    for (std::uint64_t n : {std::uint64_t{1'000'000}, std::uint64_t{1'000'000'000'000}}) {
        const std::size_t before = __sanitizer_get_current_allocated_bytes();
        TicketMachine machine(n, 4);
        for (std::size_t drawn = 0; drawn <= 50'000; ++drawn) {
            if (drawn % 100 == 0) {
                const std::size_t now = __sanitizer_get_current_allocated_bytes(), used = now > before ? now - before : 0;
                CHECK_MSG(used <= 200 * drawn + 100'000, "holds " + std::to_string(used) + " bytes after " + std::to_string(drawn) + " draws from a roll of " + std::to_string(n));
            }
            CHECK(machine.next().has_value());
        }
    }
#endif
}
