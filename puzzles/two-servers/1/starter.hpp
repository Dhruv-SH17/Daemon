#pragma once
#include <cstdint>

class Summary {
public:
    void add(std::uint64_t id) { (void)id; }     // TODO
    void remove(std::uint64_t id) { (void)id; }  // TODO

    // Whether both servers hold the same set of ids.
    bool same(const Summary& other) const {
        (void)other;
        return true;  // TODO
    }
};
