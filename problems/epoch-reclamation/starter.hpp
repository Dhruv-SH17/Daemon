#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>

class EpochDomain {
public:
    explicit EpochDomain(std::size_t slots) {
        (void)slots;  // TODO
    }

    ~EpochDomain() {
        // TODO: delete everything still waiting
    }

    EpochDomain(const EpochDomain&) = delete;
    EpochDomain& operator=(const EpochDomain&) = delete;

    void enter(std::size_t slot) {
        (void)slot;  // TODO
    }

    void exit(std::size_t slot) {
        (void)slot;  // TODO
    }

    // The object has been unlinked. Delete it once no reader can hold it.
    template <class T>
    void retire(std::size_t slot, T* object) {
        (void)slot, (void)object;  // TODO
    }

    // Tries to advance the epoch once, then deletes what is safe. Returns how many.
    std::size_t collect(std::size_t slot) {
        (void)slot;  // TODO
        return 0;
    }

    std::size_t pending(std::size_t slot) const {
        (void)slot;  // TODO
        return 0;
    }

    std::uint64_t epoch() const {
        return 0;  // TODO
    }
};
