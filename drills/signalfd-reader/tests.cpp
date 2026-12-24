#include "solution.hpp"
#include "harness.hpp"
#include <csignal>
#include <fcntl.h>
#include <poll.h>
#include <sys/wait.h>

static bool readable(int fd) {
    pollfd p{fd, POLLIN, 0};
    return ::poll(&p, 1, 0) == 1;
}
static bool is_blocked(int s) {
    sigset_t set;
    ::pthread_sigmask(SIG_BLOCK, nullptr, &set);
    return sigismember(&set, s) == 1;
}

SAMPLE("a signal becomes data") {
    SignalReader r({SIGTERM, SIGHUP});
    CHECK(!readable(r.fd()));
    CHECK(!r.next());
    ::kill(::getpid(), SIGHUP);
    CHECK(readable(r.fd()));
    const auto got = r.next();
    CHECK(got.has_value());
    CHECK_EQ(got->signal, SIGHUP);
    CHECK_EQ(got->sender, static_cast<int>(::getpid()));
    CHECK(!r.next());
}

TEST("several signals, and repeats of one that merge") {
    SignalReader r({SIGUSR1, SIGUSR2});
    ::kill(::getpid(), SIGUSR1);
    ::kill(::getpid(), SIGUSR2);
    ::kill(::getpid(), SIGUSR1);
    int seen = 0, count = 0;
    while (const auto got = r.next()) seen += got->signal, ++count;
    CHECK_EQ(count, 2);
    CHECK_EQ(seen, SIGUSR1 + SIGUSR2);
}

TEST("a child's exit names the child") {
    SignalReader r({SIGCHLD});
    const pid_t child = ::fork();
    if (child == 0) ::_exit(0);
    pollfd p{r.fd(), POLLIN, 0};
    CHECK_EQ(::poll(&p, 1, 2000), 1);
    const auto got = r.next();
    CHECK(got.has_value());
    CHECK_EQ(got->signal, SIGCHLD);
    CHECK_EQ(got->sender, static_cast<int>(child));
    ::waitpid(child, nullptr, 0);
}

static volatile std::sig_atomic_t g_handled = 0;

TEST("other signals aren't affected") {
    ::signal(SIGUSR2, [](int) { g_handled = 1; });
    SignalReader r({SIGUSR1});
    ::raise(SIGUSR2);
    CHECK_EQ(static_cast<int>(g_handled), 1);
    CHECK(!r.next());
}

TEST("the destructor drops what is waiting, and restores the mask") {
    sigset_t hup;
    sigemptyset(&hup);
    sigaddset(&hup, SIGHUP);
    ::pthread_sigmask(SIG_BLOCK, &hup, nullptr);
    int fd;
    {
        SignalReader r({SIGTERM, SIGHUP});
        fd = r.fd();
        CHECK((::fcntl(fd, F_GETFD) & FD_CLOEXEC) != 0);
        ::kill(::getpid(), SIGTERM);  // would end the process if it were delivered later
    }
    CHECK(!is_blocked(SIGTERM));
    CHECK_MSG(is_blocked(SIGHUP), "SIGHUP was blocked before the reader existed, so it must stay blocked");
    CHECK_EQ(::fcntl(fd, F_GETFD), -1);
}
