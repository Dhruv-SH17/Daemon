#pragma once
#include <cstddef>
#include <cstdio>
#include <exception>
#include <new>
#include <stdexcept>
#include <utility>

enum Status { kOk = 0, kBadArgument = 1, kNoMemory = 2, kFailed = 3, kUnknown = 4 };

template <class F>
int call_safely(F&& f, char* message, std::size_t size) noexcept {
    (void)message, (void)size;
    std::forward<F>(f)();  // TODO: nothing may escape
    return kOk;
}
