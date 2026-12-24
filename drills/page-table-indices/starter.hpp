#pragma once
#include <cstdint>

struct VaParts { unsigned pml4, pdpt, pd, pt, offset; };

constexpr VaParts split_va(std::uint64_t va) {
    (void)va;  // TODO
    return {};
}

constexpr std::uint64_t join_va(VaParts p) {
    (void)p;  // TODO
    return 0;
}

constexpr bool is_canonical(std::uint64_t va) {
    (void)va;  // TODO
    return false;
}
