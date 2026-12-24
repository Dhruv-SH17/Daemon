#pragma once
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

struct IdHash {
    std::size_t operator()(std::uint64_t id) const {
        id ^= id >> 32;
        id *= 0x9E3779B97F4A7C15ull;
        return static_cast<std::size_t>(id ^ (id >> 32));
    }
};

template <class V, class Hash = IdHash>
class OrderMap {
public:
    explicit OrderMap(std::size_t expected = 0) {
        std::size_t cap = kMinCapacity;
        while (expected > limit(cap)) cap *= 2;
        slots_ = std::vector<Slot>(cap);
    }

    bool insert(std::uint64_t id, V value) {
        std::size_t i = locate(id);
        if (slots_[i].used) return false;
        if (size_ == limit(capacity())) {
            grow();
            i = locate(id);
        }
        slots_[i].id = id;
        slots_[i].value = std::move(value);
        slots_[i].used = true;
        ++size_;
        return true;
    }

    V* find(std::uint64_t id) {
        Slot& s = slots_[locate(id)];
        return s.used ? &s.value : nullptr;
    }
    const V* find(std::uint64_t id) const {
        const Slot& s = slots_[locate(id)];
        return s.used ? &s.value : nullptr;
    }

    bool erase(std::uint64_t id) {
        std::size_t hole = locate(id);
        if (!slots_[hole].used) return false;
        for (std::size_t j = next(hole); slots_[j].used; j = next(j)) {
            // The entry at j may fill the hole only if that isn't before its home slot. Distances are
            // measured backwards from j, modulo the capacity, so this is also right when a run wraps.
            const std::size_t from_home = (j - home(slots_[j].id)) & mask();
            const std::size_t from_hole = (j - hole) & mask();
            if (from_home + 1 > 0 && from_hole > 0) {  // BUG: moves entries before their home slot
                slots_[hole].id = slots_[j].id;
                slots_[hole].value = std::move(slots_[j].value);
                hole = j;
            }
        }
        slots_[hole].used = false;
        slots_[hole].value = V{};  // release whatever the value owned
        --size_;
        return true;
    }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return slots_.size(); }

private:
    struct Slot {
        std::uint64_t id = 0;
        V value{};
        bool used = false;  // a separate flag, because every id is valid
    };
    static constexpr std::size_t kMinCapacity = 8;

    static constexpr std::size_t limit(std::size_t cap) { return cap / 2; }
    std::size_t mask() const { return slots_.size() - 1; }
    std::size_t home(std::uint64_t id) const { return Hash{}(id) & mask(); }
    std::size_t next(std::size_t i) const { return (i + 1) & mask(); }

    // The slot that holds id, or the empty slot where it would go. The load limit guarantees one exists.
    std::size_t locate(std::uint64_t id) const {
        std::size_t i = home(id);
        while (slots_[i].used && slots_[i].id != id) i = next(i);
        return i;
    }

    void grow() {
        std::vector<Slot> old(slots_.size() * 2);
        old.swap(slots_);
        for (Slot& s : old) {
            if (!s.used) continue;
            Slot& to = slots_[locate(s.id)];
            to.id = s.id;
            to.value = std::move(s.value);
            to.used = true;
        }
    }

    std::vector<Slot> slots_;
    std::size_t size_ = 0;
};
