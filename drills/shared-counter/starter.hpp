#pragma once
#include <cstdint>

class SharedCounter {
public:
    SharedCounter() = default;  // TODO
    ~SharedCounter() = default;
    SharedCounter(const SharedCounter&) = delete;
    SharedCounter& operator=(const SharedCounter&) = delete;

    void add(std::uint64_t n) { value_ += n; }
    std::uint64_t value() const { return value_; }

private:
    std::uint64_t value_ = 0;
};
