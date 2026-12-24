#pragma once
#include <sys/wait.h>
#include <system_error>
#include <unistd.h>

struct ExitInfo {
    bool signalled;
    int code;
};

template <class F>
ExitInfo run_in_child(F f) {
    // TODO: run f in a child process instead
    return {false, f()};
}
