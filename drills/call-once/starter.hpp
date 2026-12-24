#pragma once
#include <atomic>
#include <mutex>
#include <utility>

class Once {
public:
    template <class F>
    void call(F&& f) {
        (void)f;  // TODO
    }
};
