#include "solution.hpp"
#include "harness.hpp"
#include <cerrno>
#include <csignal>
#include <filesystem>
#include <sys/wait.h>
#include <system_error>

static long open_fds() {
    return std::distance(std::filesystem::directory_iterator("/proc/self/fd"), std::filesystem::directory_iterator{});
}
static int error_from(const std::vector<std::string>& argv) {
    try {
        spawn_and_wait(argv);
    } catch (const std::system_error& e) {
        return e.code().value();
    }
    return 0;
}

SAMPLE("exit codes come back") {
    CHECK_EQ(spawn_and_wait({"true"}), 0);
    CHECK_EQ(spawn_and_wait({"sh", "-c", "exit 7"}), 7);
}

SAMPLE("a missing program throws ENOENT") {
    CHECK_EQ(error_from({"no-such-program"}), ENOENT);
    CHECK_EQ(error_from({"/no/such/program"}), ENOENT);
}

TEST("a file that isn't executable throws EACCES") { CHECK_EQ(error_from({"/etc/passwd"}), EACCES); }

TEST("a program that exits with 127 did start") { CHECK_EQ(spawn_and_wait({"sh", "-c", "exit 127"}), 127); }

TEST("a signal gives 128 plus its number") { CHECK_EQ(spawn_and_wait({"sh", "-c", "kill -9 $$"}), 128 + SIGKILL); }

TEST("arguments are passed exactly") {
    CHECK_EQ(spawn_and_wait({"sh", "-c", "[ $# -eq 3 ] && [ \"$1\" = 'a b' ] && [ -z \"$2\" ] && [ \"$3\" = '*' ]", "sh", "a b", "", "*"}), 0);
}

TEST("no zombie or descriptor is left behind") {
    const long before = open_fds();
    for (int i = 0; i < 5; ++i) {
        spawn_and_wait({"true"});
        error_from({"no-such-program"});
    }
    CHECK_EQ(open_fds(), before);
    CHECK_EQ(::waitpid(-1, nullptr, WNOHANG), -1);
    CHECK_EQ(errno, ECHILD);
}

TEST("the program gets no extra descriptors") {
    const char* count = "exit $(ls /proc/self/fd | wc -l)";
    const int plain = WEXITSTATUS(std::system(count));
    CHECK_EQ(spawn_and_wait({"sh", "-c", count}), plain);
}
