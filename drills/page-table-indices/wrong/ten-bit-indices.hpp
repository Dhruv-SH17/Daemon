#pragma once
#include <cstdint>

struct VaParts { unsigned pml4, pdpt, pd, pt, offset; };

constexpr VaParts split_va(std::uint64_t va) {
    const auto index = [va](int shift) { return static_cast<unsigned>((va >> shift) & 1023); };
    return {index(39), index(30), index(21), index(12), static_cast<unsigned>(va & 4095)};
}

constexpr std::uint64_t sign_extend_48(std::uint64_t va) {
    // Put bit 47 at the top, then shift back with a signed shift, which copies it down.
    return static_cast<std::uint64_t>(static_cast<std::int64_t>(va << 16) >> 16);
}

constexpr std::uint64_t join_va(VaParts p) {
    return sign_extend_48(std::uint64_t{p.pml4} << 39 | std::uint64_t{p.pdpt} << 30 | std::uint64_t{p.pd} << 21 |
                          std::uint64_t{p.pt} << 12 | p.offset);
}

constexpr bool is_canonical(std::uint64_t va) { return sign_extend_48(va) == va; }
