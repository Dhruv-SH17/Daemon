#pragma once
#include <atomic>

template <class T>
class TripleBuffer {
public:
    // Writer thread only.
    void write(const T& value) {
        (void)value;  // TODO
    }

    // Reader thread only. Returns false if there's nothing new.
    bool read(T& out) {
        (void)out;  // TODO
        return false;
    }

private:
    T buffers_[3]{};
};
