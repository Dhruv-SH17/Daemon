#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

class Gshare {
public:
    explicit Gshare(int bits) : mask_((std::uint64_t{1} << bits) - 1), counters_(std::size_t{1} << bits, 1) {}

    bool predict(std::uint64_t pc) const { return counters_[index(pc)] >= 2; }

    void update(std::uint64_t pc, bool taken) {
        std::uint8_t& c = counters_[index(pc)];  // found with the history that predict saw
        if (taken && c < 3) ++c;
        if (!taken && c > 0) --c;
        history_ = ((history_ << 1) | (taken ? 1 : 0)) & mask_;
    }

private:
    std::size_t index(std::uint64_t pc) const { return static_cast<std::size_t>((pc ^ history_) & mask_); }

    std::uint64_t mask_;
    std::uint64_t history_ = 0;
    std::vector<std::uint8_t> counters_;
};
