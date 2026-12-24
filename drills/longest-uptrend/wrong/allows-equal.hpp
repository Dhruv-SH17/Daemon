#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

inline std::size_t longest_uptrend(const std::vector<std::int64_t>& prices) {
    std::vector<std::int64_t> ends;  // ends[k]: the lowest final price of any rise of length k + 1
    for (const std::int64_t p : prices) {
        const auto it = std::upper_bound(ends.begin(), ends.end(), p);
        if (it == ends.end()) ends.push_back(p);  // extends the longest rise
        else *it = p;                             // the same length, with a lower or equal end
    }
    return ends.size();
}
