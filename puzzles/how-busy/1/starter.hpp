#pragma once
#include <cstdint>

class EventCounter {
public:
    // No call to count will ask for a longer window than this.
    explicit EventCounter(std::int64_t longest) { (void)longest; }

    // One event has just happened.
    void record(std::int64_t now) { (void)now; }  // TODO

    // How many events happened in the last `window`?
    std::uint64_t count(std::int64_t now, std::int64_t window) {
        (void)now, (void)window;
        return 0;  // TODO
    }
};
