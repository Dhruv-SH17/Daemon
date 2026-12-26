#pragma once
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

using Probe = std::function<bool(std::uint64_t load)>;  // true if it says that the system broke

inline std::optional<std::uint64_t> breaking_point(const Probe& probe, std::uint64_t max_load, int wrong) {
    // We believe that `fine` is fine and `breaks` breaks. 0 and `end` are never tried: they hold by definition.
    struct Range { std::uint64_t fine, breaks; };
    const std::uint64_t end = max_load + 1;
    std::vector<Range> path{{0, end}};  // how we got here, so that we can go back
    int confirmed = 0;                  // how many more times the last range has passed than failed, once it's a single load

    while (true) {
        const Range now = path.back();
        const bool holds = (now.fine == 0 || !probe(now.fine)) && (now.breaks == end || probe(now.breaks));
        if (!holds) {
            if (confirmed > 0) --confirmed;
            else path.pop_back();  // never the first range, because its ends always hold
        } else if (now.breaks - now.fine > 1) {
            const std::uint64_t mid = now.fine + (now.breaks - now.fine) / 2;
            path.push_back(probe(mid) ? Range{now.fine, mid} : Range{mid, now.breaks});
        } else if (++confirmed > wrong) {  // if this were false, each of these would have needed a wrong result
            if (now.breaks == end) return std::nullopt;
            return now.breaks;
        }
    }
}
