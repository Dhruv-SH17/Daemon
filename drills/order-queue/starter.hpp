#pragma once
#include <cstddef>
#include <cstdint>

struct Order {
    std::uint64_t id = 0;
    std::uint32_t qty = 0;
    Order* prev = nullptr;
    Order* next = nullptr;
};

class LevelQueue {
public:
    void push_back(Order& o) { (void)o; }                                  // TODO
    void remove(Order& o) { (void)o; }                                     // TODO
    void reduce(Order& o, std::uint32_t by) { (void)o; (void)by; }         // TODO
    Order* front() const { return nullptr; }                               // TODO
    std::uint64_t total_qty() const { return 0; }                          // TODO
    std::size_t size() const { return 0; }                                 // TODO
};
