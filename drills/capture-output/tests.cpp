#include "solution.hpp"
#include "harness.hpp"
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <sys/wait.h>

static long open_fds() {
    return std::distance(std::filesystem::directory_iterator("/proc/self/fd"), std::filesystem::directory_iterator{});
}

SAMPLE("text and exit code") {
    Output a = capture({"echo", "hello"});
    CHECK_EQ(a.text, std::string("hello\n"));
    CHECK_EQ(a.status, 0);
    Output b = capture({"sh", "-c", "echo a; exit 3"});
    CHECK_EQ(b.text, std::string("a\n"));
    CHECK_EQ(b.status, 3);
}

TEST("output larger than the pipe, with zero bytes") {
    // Some versions of head enlarge the pipe to 1 MiB, so this has to be well over that.
    Output o = capture({"head", "-c", "4000000", "/dev/zero"});
    CHECK_EQ(o.text.size(), 4'000'000u);
    CHECK_EQ(o.text.find_first_not_of('\0'), std::string::npos);
    CHECK_EQ(o.status, 0);
}

TEST("output that arrives in pieces") {
    CHECK_EQ(capture({"sh", "-c", "printf one; sleep 0.1; printf two; sleep 0.1; printf three"}).text, std::string("onetwothree"));
}

TEST("no output, a signal, and a missing program") {
    CHECK_EQ(capture({"true"}).text, std::string(""));
    Output s = capture({"sh", "-c", "echo x; kill -9 $$"});
    CHECK_EQ(s.text, std::string("x\n"));
    CHECK_EQ(s.status, 128 + SIGKILL);
    Output m = capture({"no-such-program"});
    CHECK_EQ(m.text, std::string(""));
    CHECK_EQ(m.status, 127);
}

TEST("nothing is left behind") {
    const long before = open_fds();
    for (int i = 0; i < 5; ++i) capture({"echo", "x"});
    CHECK_EQ(open_fds(), before);
    CHECK_EQ(::waitpid(-1, nullptr, WNOHANG), -1);
    CHECK_EQ(errno, ECHILD);
}

TEST("the program gets no extra descriptors") {
    const char* count = "echo $(ls /proc/self/fd | wc -l)";
    const int plain = WEXITSTATUS(std::system("exit $(ls /proc/self/fd | wc -l)"));
    CHECK_EQ(capture({"sh", "-c", count}).text, std::to_string(plain) + "\n");
}
