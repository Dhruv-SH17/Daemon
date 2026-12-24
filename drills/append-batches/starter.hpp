#pragma once
#include <algorithm>
#include <cstddef>
#include <span>
#include <vector>

struct Tick {
    long time;
    double price;
};

// TODO: this reallocates on every call, and breaks if the batch is part of the history.
inline void append(std::vector<Tick>& history, std::span<const Tick> batch) {
    history.reserve(history.size() + batch.size());
    for (const Tick& t : batch) history.push_back(t);
}
