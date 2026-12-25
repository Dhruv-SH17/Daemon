#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <exception>
#include <new>
#include <stdexcept>
#include <utility>

enum Status { kOk = 0, kBadArgument = 1, kNoMemory = 2, kFailed = 3, kUnknown = 4 };

template <class F>
int call_safely(F&& f, char* message, std::size_t size) noexcept {
    auto report = [&](int status, const char* text) {
        if (size > 0) std::memcpy(message, text, std::min(size, std::strlen(text) + 1));
        return status;
    };
    try {
        std::forward<F>(f)();
        return report(kOk, "");
    } catch (const std::invalid_argument& e) {
        return report(kBadArgument, e.what());
    } catch (const std::bad_alloc& e) {
        return report(kNoMemory, e.what());
    } catch (const std::exception& e) {
        return report(kFailed, e.what());
    } catch (...) {
        return report(kUnknown, "unknown error");
    }
}
