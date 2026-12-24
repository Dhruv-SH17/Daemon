#pragma once
#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

template <class T>
class Reservoir {
public:
    Reservoir(std::size_t k, std::function<std::size_t(std::size_t)> below)
        : k_(k), below_(std::move(below)) {
        sample_.reserve(k_);
    }

    void add(T item) {
        ++seen_;
        if (sample_.size() < k_) {
            sample_.push_back(std::move(item));
            return;
        }
        // The new item is kept with probability k / seen_, in a random place.
        const std::size_t j = below_(seen_ - 1);
        if (j < k_) sample_[j] = std::move(item);
    }

    const std::vector<T>& sample() const { return sample_; }

private:
    std::size_t k_;
    std::size_t seen_ = 0;
    std::function<std::size_t(std::size_t)> below_;
    std::vector<T> sample_;
};
