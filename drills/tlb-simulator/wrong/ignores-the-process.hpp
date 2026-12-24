#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

class Tlb {
public:
    explicit Tlb(std::size_t entries) : capacity_(entries) { used_.reserve(entries); }

    bool access(std::uint16_t asid, std::uint64_t va) {
        const Entry e{va / kPage, 0};
        (void)asid;
        auto it = std::find(used_.begin(), used_.end(), e);
        const bool hit = it != used_.end();
        if (!hit) {
            if (used_.size() < capacity_) used_.push_back(e);
            else used_.back() = e;  // the last entry is the least recently used
            it = used_.end() - 1;
        }
        std::rotate(used_.begin(), it, it + 1);  // move it to the front
        return hit;
    }

    void invalidate(std::uint16_t asid, std::uint64_t va) { std::erase(used_, Entry{va / kPage, asid}); }
    void flush(std::uint16_t asid) { std::erase_if(used_, [&](const Entry& e) { return e.asid == asid; }); }
    std::size_t size() const { return used_.size(); }

private:
    static constexpr std::uint64_t kPage = 4096;
    struct Entry {
        std::uint64_t page;
        std::uint16_t asid;
        bool operator==(const Entry&) const = default;
    };

    std::size_t capacity_;
    std::vector<Entry> used_;  // most recently used first
};
