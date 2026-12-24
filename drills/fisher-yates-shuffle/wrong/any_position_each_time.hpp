#pragma once
#include <cstddef>
#include <utility>
#include <vector>

template <class T, class Below>
void shuffle_in_place(std::vector<T>& v, Below&& below) {
    // Positions from i onwards are final. Position i - 1 gets any of the i elements still unplaced.
    for (std::size_t i = v.size(); i > 1; --i) {
        const std::size_t j = below(v.size());
        if (j != i - 1) std::swap(v[i - 1], v[j]);
    }
}
