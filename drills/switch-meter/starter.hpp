#pragma once
#include <sys/resource.h>

struct Switches {
    long voluntary;
    long involuntary;
};

template <class F>
Switches count_switches(F&& f) {
    f();
    return {0, 0};  // TODO
}
