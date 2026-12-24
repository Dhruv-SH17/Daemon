#pragma once
#include <sys/resource.h>

struct Switches {
    long voluntary;
    long involuntary;
};

template <class F>
Switches count_switches(F&& f) {
    rusage before{}, after{};
    ::getrusage(RUSAGE_THREAD, &before);
    f();
    ::getrusage(RUSAGE_THREAD, &after);
    return {after.ru_nvcsw - before.ru_nvcsw, after.ru_nivcsw - before.ru_nivcsw};
}
