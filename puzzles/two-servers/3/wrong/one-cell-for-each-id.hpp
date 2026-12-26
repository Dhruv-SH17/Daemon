#pragma once
#include <array>
#include <cstddef>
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
    void add(std::uint64_t id) { put(id, 1); }
    void remove(std::uint64_t id) { put(id, -1); }

    // Whether both servers hold the same set of ids. Different sets agree with a negligible chance.
    bool same(const Summary& other) const { return cells_ == other.cells_; }

    // What differs. Empty if there's too much to work out, and never a wrong or partial list.
    std::optional<Differences> differences(const Summary& other) const {
        // What both servers hold cancels, so this is a summary of the differences alone.
        Summary left = *this;
        for (std::size_t i = 0; i < left.cells_.size(); ++i) left.cells_[i].subtract(other.cells_[i]);

        Differences found;
        bool progress = true;
        while (progress) {
            progress = false;
            for (std::size_t i = 0; i < left.cells_.size(); ++i) {
                const Cell cell = left.cells_[i];
                if (!cell.holds_one()) continue;
                if (found.only_here.size() + found.only_there.size() == left.cells_.size()) return std::nullopt;
                (cell.count == 1 ? found.only_here : found.only_there).push_back(cell.ids);
                left.put(cell.ids, -cell.count);  // out of all its cells, which may leave another with one id
                progress = true;
            }
        }
        if (!left.same(Summary{})) return std::nullopt;
        return found;
    }

private:
    static constexpr std::size_t kRows = 1, kColumns = 256;

    struct Cell {
        std::int64_t count = 0;
        std::uint64_t ids = 0, checks = 0;

        bool operator==(const Cell&) const = default;
        void put(std::uint64_t id, std::int64_t times) { count += times, ids ^= id, checks ^= mix(id); }
        void subtract(const Cell& other) { count -= other.count, ids ^= other.ids, checks ^= other.checks; }
        bool holds_one() const { return (count == 1 || count == -1) && checks == mix(ids); }
    };

    // Each id goes in one cell of every row.
    void put(std::uint64_t id, std::int64_t times) {
        for (std::size_t row = 0; row < kRows; ++row)
            cells_[row * kColumns + mix(mix(id) + row) % kColumns].put(id, times);
    }

    std::array<Cell, kRows * kColumns> cells_{};
};
