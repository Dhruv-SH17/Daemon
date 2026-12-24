#pragma once
#include <cerrno>
#include <sched.h>
#include <system_error>
#include <unistd.h>

class PinnedScope {
public:
    explicit PinnedScope(int cpu) {
        if (cpu < 0 || cpu >= CPU_SETSIZE) fail(EINVAL);
        if (::sched_getaffinity(0, sizeof old_, &old_) != 0) fail(errno);
        cpu_set_t one;
        CPU_ZERO(&one);
        CPU_SET(cpu, &one);
        if (::sched_setaffinity(::getpid(), sizeof one, &one) != 0) fail(errno);  // 0 means this thread
    }
    ~PinnedScope() { ::sched_setaffinity(0, sizeof old_, &old_); }

    PinnedScope(const PinnedScope&) = delete;
    PinnedScope& operator=(const PinnedScope&) = delete;

private:
    [[noreturn]] static void fail(int error) {
        throw std::system_error(error, std::generic_category(), "PinnedScope");
    }

    cpu_set_t old_;
};
