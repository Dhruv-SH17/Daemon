#include "solution.hpp"
#include "harness.hpp"
#include <cerrno>
#include <csignal>
#include <stdexcept>
#include <sys/time.h>

SAMPLE("the exit code comes back, and memory isn't shared") {
    int x = 1;
    ExitInfo a = run_in_child([&] { x = 99; return 7; });
    CHECK(!a.signalled);
    CHECK_EQ(a.code, 7);
    CHECK_EQ(x, 1);
}

SAMPLE("death by signal is reported as a signal") {
    ExitInfo b = run_in_child([] { ::raise(SIGKILL); return 0; });
    CHECK(b.signalled);
    CHECK_EQ(b.code, SIGKILL);
}

TEST("0 and 255 are ordinary exit codes") {
    CHECK_EQ(run_in_child([] { return 0; }).code, 0);
    ExitInfo e = run_in_child([] { return 255; });
    CHECK(!e.signalled);
    CHECK_EQ(e.code, 255);
}

TEST("an exception becomes 125") {
    ExitInfo e = run_in_child([]() -> int { throw std::runtime_error("no"); });
    CHECK(!e.signalled);
    CHECK_EQ(e.code, 125);
}

static int g_pipe[2];
static pid_t g_parent;

TEST("the child doesn't run the parent's exit handlers") {
    CHECK_EQ(::pipe(g_pipe), 0);
    g_parent = ::getpid();
    std::atexit([] {
        if (::getpid() != g_parent) {
            [[maybe_unused]] auto n = ::write(g_pipe[1], "x", 1);
        }
    });
    run_in_child([] { return 0; });
    ::close(g_pipe[1]);
    char c;
    CHECK_MSG(::read(g_pipe[0], &c, 1) == 0, "an atexit handler ran in the child");
    ::close(g_pipe[0]);
}

TEST("other children are left alone, and no zombie remains") {
    const pid_t other = ::fork();
    if (other == 0) ::_exit(99);
    ::usleep(50'000);  // let it finish first
    CHECK_EQ(run_in_child([] { return 3; }).code, 3);
    int status = 0;
    CHECK_EQ(::waitpid(other, &status, 0), other);
    CHECK_EQ(WEXITSTATUS(status), 99);
    CHECK_EQ(::waitpid(-1, &status, WNOHANG), -1);
    CHECK_EQ(errno, ECHILD);
}

TEST("a signal during the wait doesn't end it") {
    struct sigaction sa {};
    sa.sa_handler = [](int) {};  // no SA_RESTART, so waitpid can fail with EINTR
    ::sigaction(SIGALRM, &sa, nullptr);
    itimerval every{{0, 20'000}, {0, 20'000}};
    ::setitimer(ITIMER_REAL, &every, nullptr);
    ExitInfo e = run_in_child([] {
        ::usleep(150'000);  // timers aren't inherited by the child
        return 4;
    });
    itimerval off{};
    ::setitimer(ITIMER_REAL, &off, nullptr);
    CHECK(!e.signalled);
    CHECK_EQ(e.code, 4);
}
