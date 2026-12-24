#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

class TwoBitCounter {
public:
    bool predict() const { return value_ >= 2; }

    void update(bool taken) {
        if (taken && value_ < 3) ++value_;
        if (!taken && value_ > 0) --value_;
    }

private:
    int value_ = 0;
};

struct Branch { std::uint64_t pc; bool taken; };

inline std::size_t mispredictions(std::span<const Branch> trace, std::size_t table_size) {
    std::vector<TwoBitCounter> table(table_size);
    std::size_t wrong = 0;
    for (const Branch& b : trace) {
        TwoBitCounter& c = table[b.pc % table_size];
        c.update(b.taken);
        wrong += c.predict() != b.taken;
    }
    return wrong;
}
