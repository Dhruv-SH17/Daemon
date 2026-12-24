#include "solution.hpp"
#include "harness.hpp"
#include <cerrno>
#include <chrono>
#include <csignal>
#include <filesystem>
#include <poll.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

using Clock = std::chrono::steady_clock;
static double ms_since(Clock::time_point t) { return std::chrono::duration<double, std::milli>(Clock::now() - t).count(); }

SAMPLE("a program that ends in time") {
    Outcome o = run_with_timeout({"sh", "-c", "exit 3"}, 3000);
    CHECK(!o.timed_out);
    CHECK_EQ(o.status, 3);
}

SAMPLE("a program that doesn't") {
    const auto start = Clock::now();
    Outcome o = run_with_timeout({"sleep", "3"}, 100);
    const double ms = ms_since(start);
    CHECK(o.timed_out);
    CHECK_EQ(o.status, 128 + SIGKILL);
    CHECK_MSG(ms >= 95 && ms < 1500, "it took " + std::to_string(ms) + " ms, with a limit of 100 ms");
}

TEST("returns as soon as the program ends") {
    const auto start = Clock::now();
    CHECK_EQ(run_with_timeout({"sleep", "0.2"}, 3000).status, 0);
    CHECK_MSG(ms_since(start) < 1500, "it waited for the whole time limit");
}

TEST("killed by its own signal, and a missing program") {
    Outcome o = run_with_timeout({"sh", "-c", "kill -9 $$"}, 3000);
    CHECK(!o.timed_out);
    CHECK_EQ(o.status, 128 + SIGKILL);
    CHECK_EQ(run_with_timeout({"no-such-program"}, 3000).status, 127);
}

TEST("everything that the program started is killed too") {
    int fds[2];
    CHECK_EQ(::pipe(fds), 0);
    // Both processes inherit the write end, so end of file means that both have gone.
    Outcome o = run_with_timeout({"sh", "-c", "sleep 3 & wait"}, 200);
    CHECK(o.timed_out);
    ::close(fds[1]);
    pollfd p{fds[0], POLLIN, 0};
    CHECK_MSG(::poll(&p, 1, 1000) == 1, "a process started by the shell is still running");
    ::close(fds[0]);
}

TEST("waits without spinning or polling") {
    rusage a{}, b{};
    ::getrusage(RUSAGE_SELF, &a);
    run_with_timeout({"sleep", "0.5"}, 3000);
    ::getrusage(RUSAGE_SELF, &b);
    const auto cpu_ms = [](const rusage& u) {
        return static_cast<double>(u.ru_utime.tv_sec + u.ru_stime.tv_sec) * 1e3 + static_cast<double>(u.ru_utime.tv_usec + u.ru_stime.tv_usec) / 1e3;
    };
    CHECK_MSG(cpu_ms(b) - cpu_ms(a) < 200, "the wait used " + std::to_string(cpu_ms(b) - cpu_ms(a)) + " ms of CPU");
    CHECK_MSG(b.ru_nvcsw - a.ru_nvcsw < 20, "the wait woke up " + std::to_string(b.ru_nvcsw - a.ru_nvcsw) + " times");
}

TEST("nothing is left behind") {
    const auto fds = [] { return std::distance(std::filesystem::directory_iterator("/proc/self/fd"), std::filesystem::directory_iterator{}); };
    const auto before = fds();
    run_with_timeout({"true"}, 1000);
    run_with_timeout({"sleep", "3"}, 30);
    CHECK_EQ(fds(), before);
    CHECK_EQ(::waitpid(-1, nullptr, WNOHANG), -1);
    CHECK_EQ(errno, ECHILD);
}
