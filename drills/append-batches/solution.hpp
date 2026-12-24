#pragma once
#include <algorithm>
#include <cstddef>
#include <span>
#include <vector>

struct Tick {
    long time;
    double price;
};

inline void append(std::vector<Tick>& history, std::span<const Tick> batch) {
    const std::size_t needed = history.size() + batch.size();
    if (needed <= history.capacity()) {
        for (const Tick& t : batch) history.push_back(t);  // can't reallocate, so the batch stays valid
        return;
    }
    std::vector<Tick> bigger;
    bigger.reserve(std::max(needed, history.capacity() * 2));  // keep the growth geometric
    bigger.insert(bigger.end(), history.begin(), history.end());
    bigger.insert(bigger.end(), batch.begin(), batch.end());  // the old array is still alive here
    history.swap(bigger);
}
