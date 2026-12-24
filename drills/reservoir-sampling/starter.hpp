#pragma once
#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

template <class T>
class Reservoir {
public:
    Reservoir(std::size_t k, std::function<std::size_t(std::size_t)> below) {
        (void)k;  // TODO
        (void)below;
    }

    void add(T item) {
        (void)item;  // TODO
    }

    const std::vector<T>& sample() const { return sample_; }

private:
    std::vector<T> sample_;
};
