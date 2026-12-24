#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

struct Handle { std::uint32_t index = 0; std::uint32_t generation = 0; };

template <class T>
class SlotMap {
public:
    Handle insert(T value) {
        std::uint32_t slot;
        if (!free_.empty()) {
            slot = free_.back();
            free_.pop_back();
        } else {
            slot = static_cast<std::uint32_t>(slots_.size());
            slots_.push_back({0, 1});  // generations start at 1, so Handle{} never matches
        }
        slots_[slot].position = static_cast<std::uint32_t>(values_.size());
        values_.push_back(std::move(value));
        owner_.push_back(slot);
        return {slot, slots_[slot].generation};
    }

    T* get(Handle h) { return valid(h) ? &values_[slots_[h.index].position] : nullptr; }

    bool erase(Handle h) {
        if (!valid(h)) return false;
        const std::uint32_t hole = slots_[h.index].position;
        if (hole + 1 != values_.size()) {
            values_[hole] = std::move(values_.back());
            owner_[hole] = owner_.back();
            slots_[owner_[hole]].position = hole;  // tell the moved value's slot
        }
        values_.pop_back();
        owner_.pop_back();
        ++slots_[h.index].generation;  // every handle to this slot is now stale
        free_.push_back(h.index);
        return true;
    }

    std::span<T> values() { return values_; }
    std::size_t size() const { return values_.size(); }

private:
    struct Slot {
        std::uint32_t position;    // where the value is in values_
        std::uint32_t generation;
    };

    bool valid(Handle h) const { return h.index < slots_.size() && slots_[h.index].generation == h.generation; }

    std::vector<T> values_;             // packed
    std::vector<std::uint32_t> owner_;  // owner_[i] is the slot of values_[i]
    std::vector<Slot> slots_;
    std::vector<std::uint32_t> free_;
};
