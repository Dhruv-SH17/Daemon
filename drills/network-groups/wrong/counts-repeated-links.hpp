#pragma once
#include <cstddef>
#include <numeric>
#include <utility>
#include <vector>

class Network {
public:
    explicit Network(std::size_t n) : parent_(n), size_(n, 1), groups_(n) { std::iota(parent_.begin(), parent_.end(), std::size_t{0}); }

    bool link(std::size_t a, std::size_t b) {
        a = root(a), b = root(b);
        if (a == b) {
            --groups_;
            return false;
        }
        if (size_[a] < size_[b]) std::swap(a, b);
        parent_[b] = a;  // the smaller group goes under the larger
        size_[a] += size_[b];
        --groups_;
        return true;
    }

    bool connected(std::size_t a, std::size_t b) { return root(a) == root(b); }
    std::size_t group_size(std::size_t a) { return size_[root(a)]; }
    std::size_t groups() const { return groups_; }

private:
    std::size_t root(std::size_t x) {
        while (parent_[x] != x) x = parent_[x] = parent_[parent_[x]];  // halves the path as it goes
        return x;
    }

    std::vector<std::size_t> parent_, size_;  // size_ is only right for roots
    std::size_t groups_;
};
