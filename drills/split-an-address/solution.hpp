#pragma once
#include <cstddef>
#include <cstdint>

struct CacheShape   { std::size_t size, ways, line; };
struct AddressParts { std::uint64_t tag, set, offset; };

constexpr std::size_t set_count(CacheShape c) { return c.size / (c.ways * c.line); }

constexpr AddressParts split(std::uint64_t addr, CacheShape c) {
    // Hardware just picks out bits. Dividing by a power of two is the same thing.
    const std::uint64_t line_number = addr / c.line;
    return {line_number / set_count(c), line_number % set_count(c), addr % c.line};
}

constexpr std::uint64_t join(AddressParts p, CacheShape c) {
    return (p.tag * set_count(c) + p.set) * c.line + p.offset;
}
