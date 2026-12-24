#pragma once
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <type_traits>

template <class T>
T load(const std::byte* p) {
    (void)p;  // TODO
    return T{};
}

inline std::int64_t order_key(double x) {
    (void)x;  // TODO
    return 0;
}

inline std::uint64_t ulp_distance(double a, double b) {
    (void)a, (void)b;  // TODO
    return 0;
}
