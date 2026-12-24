#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>

class EpochDomain {
public:
    explicit EpochDomain(std::size_t slots) : slots_(slots) {}

    ~EpochDomain() {
        for (Slot& s : slots_)
            for (const Retired& r : s.retired) r.destroy(r.object);
    }

    EpochDomain(const EpochDomain&) = delete;
    EpochDomain& operator=(const EpochDomain&) = delete;

    void enter(std::size_t slot) {
        // seq_cst: the announcement must be visible before this thread loads any shared pointer.
        slots_[slot].announced.store(epoch_.load(std::memory_order_seq_cst), std::memory_order_seq_cst);
    }

    void exit(std::size_t slot) {
        // Release: everything this thread did with the objects happens before they're deleted.
        slots_[slot].announced.store(kIdle, std::memory_order_release);
    }

    // The object has been unlinked. Delete it once no reader can hold it.
    template <class T>
    void retire(std::size_t slot, T* object) {
        slots_[slot].retired.push_back({object, [](void* p) { delete static_cast<T*>(p); },
                                        epoch_.load(std::memory_order_seq_cst)});
    }

    // Tries to advance the epoch once, then deletes what is safe. Returns how many.
    std::size_t collect(std::size_t slot) {
        try_advance();
        const std::uint64_t now = epoch_.load(std::memory_order_seq_cst);
        auto& retired = slots_[slot].retired;
        // One thread adds to this list and the epoch never falls, so the oldest are at the front.
        std::size_t n = 0;
        while (n < retired.size() && retired[n].epoch + 2 <= now) {
            retired[n].destroy(retired[n].object);
            ++n;
        }
        retired.erase(retired.begin(), retired.begin() + static_cast<std::ptrdiff_t>(n));
        return n;
    }

    std::size_t pending(std::size_t slot) const { return slots_[slot].retired.size(); }

    std::uint64_t epoch() const { return epoch_.load(std::memory_order_seq_cst); }

private:
    static constexpr std::uint64_t kIdle = ~std::uint64_t{0};

    struct Retired {
        void* object;
        void (*destroy)(void*);  // remembers the type
        std::uint64_t epoch;
    };
    struct alignas(64) Slot {  // one cache line or more each, so readers don't slow each other down
        std::atomic<std::uint64_t> announced{kIdle};
        std::vector<Retired> retired;  // used only by the slot's own thread
    };

    void try_advance() {
        std::uint64_t now = epoch_.load(std::memory_order_seq_cst);
        for (const Slot& s : slots_) {
            const std::uint64_t seen = s.announced.load(std::memory_order_seq_cst);
            if (seen != kIdle && seen != now) return;  // someone is still in an older epoch
        }
        // If this fails, another thread has just advanced it, which is as good.
        epoch_.compare_exchange_strong(now, now + 1, std::memory_order_seq_cst);
    }

    std::vector<Slot> slots_;
    alignas(64) std::atomic<std::uint64_t> epoch_{0};
};
