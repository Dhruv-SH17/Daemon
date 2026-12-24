#pragma once
#include <sched.h>
#include <system_error>

class PinnedScope {
public:
    explicit PinnedScope(int cpu) {
        (void)cpu;  // TODO
    }
    ~PinnedScope() {
        // TODO
    }
    PinnedScope(const PinnedScope&) = delete;
    PinnedScope& operator=(const PinnedScope&) = delete;
};
