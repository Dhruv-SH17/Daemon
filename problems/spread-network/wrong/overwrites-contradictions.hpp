#pragma once
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <optional>
#include <utility>
#include <vector>

class SpreadNetwork {
public:
    explicit SpreadNetwork(std::size_t contracts) : parent_(contracts), size_(contracts, 1), offset_(contracts, 0) {
        std::iota(parent_.begin(), parent_.end(), std::size_t{0});
    }

    bool quote(std::size_t a, std::size_t b, std::int64_t diff) {
        const auto [ra, da] = locate(a);
        const auto [rb, db] = locate(b);
        if (ra == rb) {
            if (da - db == diff) return true;
            if (a != ra) offset_[a] += diff - (da - db);  // BUG: accepts the newer quote
            return false;
        }
        // price(a) = price(ra) + da and price(b) = price(rb) + db, so price(rb) - price(ra) = da - db - diff.
        const std::int64_t between = da - db - diff;
        if (size_[ra] >= size_[rb]) attach(rb, ra, between);
        else attach(ra, rb, -between);
        return true;
    }

    std::optional<std::int64_t> spread(std::size_t a, std::size_t b) {
        const auto [ra, da] = locate(a);
        const auto [rb, db] = locate(b);
        if (ra != rb) return std::nullopt;
        return da - db;
    }

private:
    // The root of x's group, and price(x) - price(root). Union by size keeps this to at most log2(n) steps.
    std::pair<std::size_t, std::int64_t> locate(std::size_t x) const {
        std::int64_t total = 0;
        for (; parent_[x] != x; x = parent_[x]) total += offset_[x];
        return {x, total};
    }

    void attach(std::size_t child, std::size_t root, std::int64_t offset) {
        parent_[child] = root;
        offset_[child] = offset;
        size_[root] += size_[child];
    }

    std::vector<std::size_t> parent_, size_;  // size_ is only right for roots
    std::vector<std::int64_t> offset_;        // price(x) - price(parent_[x])
};
