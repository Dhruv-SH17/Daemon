#pragma once
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

class Splitter {
public:
    explicit Splitter(std::vector<int> sizes) : sizes_(std::move(sizes)) { std::sort(sizes_.begin(), sizes_.end()); }

    // Extends the current split with sizes_[first] or larger, until nothing is left.
    void extend(std::size_t first, int left) {
        if (left == 0) {
            found_.push_back(split_);
            return;
        }
        for (std::size_t i = first; i < sizes_.size() && sizes_[i] <= left; ++i) {  // sorted, so the rest are too big
            split_.push_back(sizes_[i]);   // choose
            extend(i + 1, left - sizes_[i]);   // explore
            split_.pop_back();             // undo
        }
    }

    std::vector<std::vector<int>> take() { return std::move(found_); }

private:
    std::vector<int> sizes_, split_;
    std::vector<std::vector<int>> found_;
};

inline std::vector<std::vector<int>> all_splits(std::vector<int> sizes, int qty) {
    Splitter s(std::move(sizes));
    s.extend(0, qty);
    return s.take();
}
