#pragma once
#include <cerrno>
#include <fcntl.h>
#include <string>
#include <sys/types.h>
#include <sys/wait.h>
#include <system_error>
#include <unistd.h>
#include <vector>

inline int spawn_and_wait(const std::vector<std::string>& argv) {
    // Allocate before the fork: the child should only make async-signal-safe calls.
    std::vector<char*> args;
    for (const std::string& a : argv) args.push_back(const_cast<char*>(a.c_str()));
    args.push_back(nullptr);

    int fds[2];
    if (::pipe2(fds, O_CLOEXEC) < 0) throw std::system_error(errno, std::generic_category(), "pipe2");

    const pid_t pid = ::fork();
    if (pid < 0) {
        const int e = errno;
        ::close(fds[0]);
        ::close(fds[1]);
        throw std::system_error(e, std::generic_category(), "fork");
    }
    if (pid == 0) {
        ::execvp(args[0], args.data());
        const int e = errno;  // only reached if the exec failed
        [[maybe_unused]] const auto n = ::write(fds[1], &e, sizeof e);
        ::_exit(127);
    }

    ::close(fds[1]);  // otherwise the read below never sees end of file
    int exec_error = 0;
    ssize_t n;
    do {
        n = ::read(fds[0], &exec_error, sizeof exec_error);
    } while (n < 0 && errno == EINTR);
    ::close(fds[0]);

    int status = 0;
    while (::waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
    if (WIFEXITED(status) && WEXITSTATUS(status) == 127) throw std::system_error(exec_error, std::generic_category(), argv[0]);
    return WIFSIGNALED(status) ? 128 + WTERMSIG(status) : WEXITSTATUS(status);
}
