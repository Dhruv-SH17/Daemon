#pragma once
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <memory>
#include <vector>

template <class T>
class HazardCell {
public:
    HazardCell(std::unique_ptr<T> initial, std::size_t readers) : current_(initial.release()), slots_(readers) {}

    ~HazardCell() {
        delete current_.load();
        for (T* p : retired_) delete p;
    }

    HazardCell(const HazardCell&) = delete;
    HazardCell& operator=(const HazardCell&) = delete;

    // The object stays alive until release(reader).
    const T& acquire(std::size_t reader) {
        std::atomic<T*>& hazard = slots_[reader].hazard;
        T* p = current_.load(std::memory_order_seq_cst);
        for (;;) {
            // The announcement must be visible before the second load, which takes seq_cst.
            hazard.store(p, std::memory_order_seq_cst);
            T* again = current_.load(std::memory_order_seq_cst);
            if (again == p) return *p;  // still current after the announcement, so the writer will see it
            p = again;
        }
    }

    // Release: the writer must see that this reader has finished with the object.
    void release(std::size_t reader) { slots_[reader].hazard.store(nullptr, std::memory_order_release); }

    // Writer thread only.
    void update(std::unique_ptr<T> next) {
        retired_.push_back(current_.exchange(next.release(), std::memory_order_seq_cst));
        std::erase_if(retired_, [&](T* p) {
            for (const Slot& s : slots_)
                if (s.hazard.load(std::memory_order_seq_cst) == p) return false;
            delete p;
            return true;
        });
    }

    // Writer thread only.
    std::size_t retired() const { return retired_.size(); }

private:
    struct alignas(64) Slot {  // one cache line each, so readers don't slow each other down
        std::atomic<T*> hazard{nullptr};
    };
    std::atomic<T*> current_;
    std::vector<Slot> slots_;
    std::vector<T*> retired_;  // used by the writer only
};
