#pragma once
#include <atomic>

template <class T>
class TripleBuffer {
public:
    // Writer thread only.
    void write(const T& value) {
        buffers_[back_] = value;
        // Release publishes the buffer just filled. Acquire makes it safe to reuse the one that comes back.
        back_ = middle_.exchange(back_ | kNew, std::memory_order_acq_rel) & kIndex;
    }

    // Reader thread only. Returns false if there's nothing new.
    bool read(T& out) {
        if (!(middle_.load(std::memory_order_relaxed) & kNew)) return false;
        // Only the reader clears kNew, so the middle buffer is still new here, and maybe even newer.
        front_ = middle_.exchange(front_, std::memory_order_relaxed) & kIndex;
        out = buffers_[front_];
        return true;
    }

private:
    static constexpr unsigned kNew = 4, kIndex = 3;
    T buffers_[3]{};
    alignas(64) std::atomic<unsigned> middle_{1};  // index of the middle buffer, plus kNew
    alignas(64) unsigned back_ = 0;                // the writer's own buffer
    alignas(64) unsigned front_ = 2;               // the reader's own buffer
};
