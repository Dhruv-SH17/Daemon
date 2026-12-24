#pragma once
#include <cerrno>

inline long raw_syscall(long number, long a1 = 0, long a2 = 0, long a3 = 0, long a4 = 0, long a5 = 0, long a6 = 0) {
    // TODO
    (void)number, (void)a1, (void)a2, (void)a3, (void)a4, (void)a5, (void)a6;
    return 0;
}

inline long to_errno(long result) {
    return result;  // TODO
}
