#pragma once
#include <algorithm>
#include <cstddef>
#include <numeric>
#include <string_view>
#include <vector>

inline int edit_distance(std::string_view a, std::string_view b) {
    std::vector<int> row(b.size() + 1);  // row[j]: from the first i characters of a to the first j of b
    std::iota(row.begin(), row.end(), 0);
    for (std::size_t i = 1; i <= a.size(); ++i) {
        int diagonal = row[0];  // the previous row's value at j - 1
        row[0] = static_cast<int>(i);
        for (std::size_t j = 1; j <= b.size(); ++j) {
            const int above = row[j];
            if (a[i - 1] == b[j - 1]) row[j] = diagonal;
            else row[j] = 1 + std::min({diagonal, above, row[j - 1]});  // replace, delete, insert
            diagonal = row[j];
        }
    }
    return row.back();
}
