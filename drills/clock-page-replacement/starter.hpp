#pragma once
#include <vector>

class ClockCache {
public:
    explicit ClockCache(int frames) {
        (void)frames;  // TODO
    }

    int access(int page) {
        (void)page;  // TODO
        return -1;
    }
};
