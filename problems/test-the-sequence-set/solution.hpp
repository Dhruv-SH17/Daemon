#pragma once
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

// Holds one flag for each number. Slow and wasteful, but there's nowhere for a bug to hide.
class Model {
public:
    explicit Model(std::size_t size) : has_(size, false) {}

    void add(std::uint64_t first, std::uint64_t last) {
        for (std::uint64_t i = first; i <= last; ++i) has_[i] = true;
    }
    bool contains(std::uint64_t seq) const { return seq < has_.size() && has_[seq]; }
    std::uint64_t count() const {
        std::uint64_t n = 0;
        for (bool b : has_) n += b;
        return n;
    }
    std::size_t ranges() const {
        std::size_t n = 0;
        for (std::size_t i = 0; i < has_.size(); ++i) n += has_[i] && (i == 0 || !has_[i - 1]);
        return n;
    }
    std::uint64_t first_missing(std::uint64_t from) const {
        while (contains(from)) ++from;
        return from;
    }

private:
    std::vector<bool> has_;
};

template <class Set>
void check_sequence_set(auto& expect) {
    // Random additions to small sets, compared with the model after each one.
    std::mt19937 rng(42);
    constexpr std::uint64_t limit = 30;
    for (int round = 0; round < 200; ++round) {
        Set set;
        Model model(limit + 8);
        std::string story;
        for (int step = 0; step < 12; ++step) {
            const std::uint64_t first = rng() % limit, last = first + rng() % 7;
            // The text is only built for a failure, which keeps this fast.
            auto same = [&](std::uint64_t got, std::uint64_t want, const char* what, std::uint64_t arg = 0) {
                if (got != want) expect(false, story + "then " + what + " " + std::to_string(arg));
            };
            same(set.contains(first), model.contains(first), "contains", first);  // before, and right after
            set.add(first, last);
            model.add(first, last);
            story += "add(" + std::to_string(first) + ", " + std::to_string(last) + ") ";
            same(set.contains(first), true, "contains", first);
            same(set.count(), model.count(), "count");
            same(set.ranges(), model.ranges(), "ranges");
            for (std::uint64_t i = 0; i < limit + 10; ++i) {
                same(set.contains(i), model.contains(i), "contains", i);
                same(set.first_missing(i), model.first_missing(i), "first_missing", i);
            }
        }
    }

    // The model can't hold large numbers, so these are written out.
    Set empty;
    expect(empty.count() == 0 && empty.ranges() == 0 && !empty.contains(0) && empty.first_missing(5) == 5, "an empty set");

    constexpr std::uint64_t top = 1'000'000'000'000'000;
    Set large;
    large.add(5, 5);
    large.add(top - 10, top);
    expect(large.count() == 12 && large.ranges() == 2, "numbers near the limit");
    expect(large.contains(top) && large.contains(5) && !large.contains(top - 11), "contains, near the limit");
    large.add(0, top);
    expect(large.count() == top + 1 && large.ranges() == 1, "one range over everything");

    // Many ranges that don't touch. Then fill the gaps.
    Set many;
    constexpr std::uint64_t n = 20'000;
    for (std::uint64_t i = 0; i < n; ++i) many.add(3 * i, 3 * i);
    expect(many.ranges() == n && many.count() == n, "many ranges");
    expect(many.contains(0) && many.contains(3 * (n - 1)), "the first and last of many ranges");
    many.add(0, 3 * n);
    expect(many.ranges() == 1 && many.count() == 3 * n + 1, "one addition covers many ranges");
}
