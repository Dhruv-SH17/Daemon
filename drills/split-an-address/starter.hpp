#pragma once
#include <cstddef>
#include <cstdint>

struct CacheShape   { std::size_t size, ways, line; };
struct AddressParts { std::uint64_t tag, set, offset; };

constexpr std::size_t set_count(CacheShape c) {
    (void)c;  // TODO
    return 1;
}

constexpr AddressParts split(std::uint64_t addr, CacheShape c) {
    (void)addr; (void)c;  // TODO
    return {};
}

constexpr std::uint64_t join(AddressParts p, CacheShape c) {
    (void)p; (void)c;  // TODO
    return 0;
}
