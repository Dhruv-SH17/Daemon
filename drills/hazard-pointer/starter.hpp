#pragma once
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <memory>
#include <vector>

template <class T>
class HazardCell {
public:
    HazardCell(std::unique_ptr<T> initial, std::size_t readers) : current_(initial.release()) {
        (void)readers;  // TODO
    }

    ~HazardCell() {
        delete current_.load();  // TODO: and the retired objects
    }

    HazardCell(const HazardCell&) = delete;
    HazardCell& operator=(const HazardCell&) = delete;

    // The object stays alive until release(reader).
    const T& acquire(std::size_t reader) {
        (void)reader;  // TODO: protect it
        return *current_.load();
    }

    void release(std::size_t reader) {
        (void)reader;  // TODO
    }

    // Writer thread only.
    void update(std::unique_ptr<T> next) {
        delete current_.exchange(next.release());  // TODO: a reader may be using it
    }

    // Writer thread only.
    std::size_t retired() const {
        return 0;  // TODO
    }

private:
    std::atomic<T*> current_;
};
