#pragma once
#include <cstddef>
#include <cstdint>
#include <new>
#include <optional>
#include <unordered_map>
#include <vector>

class FirstTouch {
public:
    FirstTouch(int nodes, std::size_t pages_per_node) { (void)nodes; (void)pages_per_node; }  // TODO

    bool access(int node, std::uint64_t address) {
        (void)node; (void)address;  // TODO
        return false;
    }

    std::optional<int> home(std::uint64_t address) const {
        (void)address;  // TODO
        return std::nullopt;
    }

    std::size_t remote_accesses() const { return 0; }  // TODO
};
