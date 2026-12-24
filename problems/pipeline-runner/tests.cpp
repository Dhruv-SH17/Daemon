#include "solution.hpp"
#include "harness.hpp"
#include <cerrno>
#include <chrono>
#include <csignal>
#include <filesystem>
#include <sys/wait.h>

static long open_fds() {
    return std::distance(std::filesystem::directory_iterator("/proc/self/fd"), std::filesystem::directory_iterator{});
}
static std::string pattern(std::size_t n) {
    std::string s(n, '\0');
    std::uint32_t x = 1;
    for (char& c : s) c = static_cast<char>((x = x * 1664525 + 1013904223) >> 24);
    return s;
}

SAMPLE("sort, uniq and head") {
    auto r = run_pipeline({{"sort"}, {"uniq", "-c"}, {"head", "-n", "1"}}, "b\na\nb\na\na\n");
    CHECK_EQ(r.output, std::string("      3 a\n"));
    CHECK_EQ(r.statuses, (std::vector<int>{0, 0, 0}));
}

SAMPLE("every status is reported") {
    auto r = run_pipeline({{"sh", "-c", "cat; exit 4"}, {"wc", "-c"}}, "hello");
    CHECK_EQ(r.output, std::string("5\n"));
    CHECK_EQ(r.statuses, (std::vector<int>{4, 0}));
}

TEST("one program, with and without input") {
    CHECK_EQ(run_pipeline({{"cat"}}, "x").output, std::string("x"));
    auto r = run_pipeline({{"cat"}}, "");
    CHECK_EQ(r.output, std::string(""));
    CHECK_EQ(r.statuses, std::vector<int>{0});
}

TEST("5 MB of binary data goes through three programs") {
    const std::string in = pattern(5'000'000);
    auto r = run_pipeline({{"cat"}, {"cat"}, {"cat"}}, in);
    CHECK_EQ(r.output.size(), in.size());
    CHECK(r.output == in);
}

TEST("a lot of output from no input") {
    CHECK_EQ(run_pipeline({{"head", "-c", "3000000", "/dev/zero"}}, "").output.size(), 3'000'000u);
}

TEST("output that starts before the input is finished with") {
    // Writes 200 kB before it reads anything, so both pipes are full at once.
    auto r = run_pipeline({{"sh", "-c", "head -c 200000 /dev/zero; cat"}}, std::string(300'000, 'q'));
    CHECK_EQ(r.output.size(), 500'000u);
    CHECK_EQ(r.output.back(), 'q');
}

TEST("a program that doesn't read its input") {
    const std::string in(2'000'000, 'x');
    auto a = run_pipeline({{"head", "-c", "3"}}, in);
    CHECK_EQ(a.output, std::string("xxx"));
    CHECK_EQ(a.statuses, std::vector<int>{0});
    // It closes its input, then goes on writing.
    auto b = run_pipeline({{"sh", "-c", "exec 0</dev/null; sleep 0.2; echo late"}}, in);
    CHECK_EQ(b.output, std::string("late\n"));
}

TEST("SIGPIPE still ends a program inside the pipeline") {
    auto r = run_pipeline({{"yes"}, {"head", "-n", "1"}}, "");
    CHECK_EQ(r.output, std::string("y\n"));
    CHECK_EQ(r.statuses, (std::vector<int>{128 + SIGPIPE, 0}));
}

TEST("a program that can't be started") {
    auto r = run_pipeline({{"no-such-program"}, {"wc", "-c"}}, std::string(200'000, 'x'));
    CHECK_EQ(r.output, std::string("0\n"));
    CHECK_EQ(r.statuses, (std::vector<int>{127, 0}));
    CHECK_EQ(run_pipeline({{"echo", "x"}, {"no-such-program"}}, "").statuses.back(), 127);
}

TEST("death by signal in the middle") {
    auto r = run_pipeline({{"cat"}, {"sh", "-c", "echo part; kill -9 $$"}, {"cat"}}, "in");
    CHECK_EQ(r.output, std::string("part\n"));
    CHECK_EQ(r.statuses[1], 128 + SIGKILL);
    CHECK_EQ(r.statuses[2], 0);
}

TEST("the programs run at the same time") {
    const auto start = std::chrono::steady_clock::now();
    run_pipeline({{"sleep", "0.5"}, {"sleep", "0.5"}, {"sleep", "0.5"}, {"sleep", "0.5"}}, "");
    const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    CHECK_MSG(s < 1.5, "four programs of 0.5 s took " + std::to_string(s) + " s, so they ran one after another");
}

TEST("each program gets only its standard streams") {
    const char* count = "ls /proc/self/fd | wc -l";
    const std::string plain = std::to_string(WEXITSTATUS(std::system("exit $(ls /proc/self/fd | wc -l)"))) + "\n";
    CHECK_EQ(run_pipeline({{"cat"}, {"sh", "-c", count}, {"cat"}}, "").output, plain);
    CHECK_EQ(run_pipeline({{"sh", "-c", count}, {"cat"}, {"cat"}}, "").output, plain);
}

static bool pending_or_blocked(int s) {
    sigset_t pending, blocked;
    ::sigpending(&pending);
    ::pthread_sigmask(SIG_BLOCK, nullptr, &blocked);
    return sigismember(&pending, s) || sigismember(&blocked, s);
}

TEST("the caller is left as it was") {
    const pid_t mine = ::fork();
    if (mine == 0) ::_exit(77);
    const long before = open_fds();
    for (int i = 0; i < 4; ++i) run_pipeline({{"head", "-c", "1"}, {"no-such-program"}, {"cat"}}, std::string(500'000, 'x'));
    CHECK_EQ(open_fds(), before);
    CHECK_MSG(!pending_or_blocked(SIGPIPE), "SIGPIPE is still blocked or pending");
    struct sigaction now {};
    ::sigaction(SIGPIPE, nullptr, &now);
    CHECK_MSG(now.sa_handler == SIG_DFL, "the action for SIGPIPE was not restored");
    int status = 0;
    CHECK_EQ(::waitpid(mine, &status, 0), mine);
    CHECK_EQ(WEXITSTATUS(status), 77);
    CHECK_EQ(::waitpid(-1, &status, WNOHANG), -1);
    CHECK_EQ(errno, ECHILD);
}
