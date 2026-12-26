#pragma once
#include <cstdint>

// Turns a number into one that looks random. Any change to x changes about half of the bits of the result.
constexpr std::uint64_t mix(std::uint64_t x) {
    x += 0x9e3779b97f4a7c15;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9;
    x = (x ^ (x >> 27)) * 0x94d049bb133111eb;
    return x ^ (x >> 31);
}

class Summary {
public:
    void add(std::uint64_t id) { mixed_ ^= mix(id); }
    void remove(std::uint64_t id) { mixed_ ^= mix(id); }  // the same again cancels it

    // Whether both servers hold the same set of ids. Different sets agree with a chance of about 1 in 2^64.
    bool same(const Summary& other) const { return mixed_ == other.mixed_; }

private:
    std::uint64_t mixed_ = 0;
};
