#pragma once
#include <cstdint>
#include <optional>
#include <vector>

// Turns a number into one that looks random. Any change to x changes about half of the bits of the result.
constexpr std::uint64_t mix(std::uint64_t x) {
    x += 0x9e3779b97f4a7c15;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9;
    x = (x ^ (x >> 27)) * 0x94d049bb133111eb;
    return x ^ (x >> 31);
}

struct Differences {
    std::vector<std::uint64_t> only_here;   // in this set, but not in the other
    std::vector<std::uint64_t> only_there;  // in the other set, but not in this one
};

class Summary {
public:
    void add(std::uint64_t id) { ++count_, ids_ ^= id, mixed_ ^= mix(id); }
    void remove(std::uint64_t id) { --count_, ids_ ^= id, mixed_ ^= mix(id); }

    // Whether both servers hold the same set of ids. Different sets agree with a chance of about 1 in 2^64.
    bool same(const Summary& other) const { return count_ == other.count_ && ids_ == other.ids_ && mixed_ == other.mixed_; }

    // What differs, if it's at most one id. Empty if it's more than that.
    std::optional<Differences> differences(const Summary& other) const {
        if (ids_ == other.ids_) return Differences{};
        const std::int64_t extra = count_ - other.count_;
        const std::uint64_t id = ids_ ^ other.ids_;  // everything that both hold cancels
        if ((extra != 1 && extra != -1) || (mixed_ ^ other.mixed_) != mix(id)) return std::nullopt;
        return extra == 1 ? Differences{{id}, {}} : Differences{{}, {id}};
    }

private:
    std::int64_t count_ = 0;
    std::uint64_t ids_ = 0, mixed_ = 0;
};
