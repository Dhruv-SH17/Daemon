#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

class Tlb {
public:
    explicit Tlb(std::size_t entries) { (void)entries; }  // TODO

    bool access(std::uint16_t asid, std::uint64_t va) {
        (void)asid; (void)va;  // TODO
        return false;
    }

    void invalidate(std::uint16_t asid, std::uint64_t va) { (void)asid; (void)va; }  // TODO
    void flush(std::uint16_t asid) { (void)asid; }                                   // TODO
    std::size_t size() const { return 0; }                                           // TODO
};
