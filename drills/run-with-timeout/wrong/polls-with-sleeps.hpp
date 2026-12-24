#pragma once
#include <csignal>
#include <poll.h>
#include <string>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

struct Outcome {
    bool timed_out;
    int status;
};

inline Outcome run_with_timeout(const std::vector<std::string>& argv, int timeout_ms) {
    std::vector<char*> args;
    for (const std::string& a : argv) args.push_back(const_cast<char*>(a.c_str()));
    args.push_back(nullptr);

    const pid_t pid = ::fork();
    if (pid == 0) {
        ::setpgid(0, 0);
        ::execvp(args[0], args.data());
        ::_exit(127);
    }
    ::setpgid(pid, pid);  // in both processes, so it's done whichever runs first

    // Readable once the process has ended. The number can't be reused before we reap it.
    const int pidfd = static_cast<int>(::syscall(SYS_pidfd_open, pid, 0));
    pollfd p{pidfd, POLLIN, 0};
    int waited = 0;
    while (::poll(&p, 1, 0) == 0 && waited < timeout_ms) ::usleep(1000), ++waited;
    const bool timed_out = ::poll(&p, 1, 0) == 0;
    if (timed_out) ::kill(-pid, SIGKILL);  // a negative id means the whole group
    ::close(pidfd);

    int status = 0;
    ::waitpid(pid, &status, 0);
    if (timed_out) return {true, 128 + SIGKILL};
    return {false, WIFSIGNALED(status) ? 128 + WTERMSIG(status) : WEXITSTATUS(status)};
}
