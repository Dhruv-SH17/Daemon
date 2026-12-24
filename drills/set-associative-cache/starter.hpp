#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

class Cache {
public:
    struct Result { bool hit; bool writeback; };

    Cache(std::size_t size, std::size_t ways, std::size_t line) {
        (void)size; (void)ways; (void)line;  // TODO
    }

    Result access(std::uint64_t addr, bool write) {
        (void)addr; (void)write;  // TODO
        return {false, false};
    }

    std::size_t hits() const { return 0; }
    std::size_t misses() const { return 0; }
};
