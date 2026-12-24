#pragma once
#include <atomic>

template <class T>
class TripleBuffer {
public:
    void write(const T& value) {
        buffers_[back_] = value;
        newest_.store(back_ | kNew, std::memory_order_release);
        back_ ^= 1;
    }

    bool read(T& out) {
        const unsigned seen = newest_.exchange(newest_.load(std::memory_order_relaxed) & 1, std::memory_order_acq_rel);
        if (!(seen & kNew)) return false;
        out = buffers_[seen & 1];
        return true;
    }

private:
    static constexpr unsigned kNew = 4;
    T buffers_[2]{};
    std::atomic<unsigned> newest_{0};
    unsigned back_ = 0;
};
