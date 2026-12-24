#pragma once
#include <cerrno>
#include <sys/types.h>
#include <sys/wait.h>
#include <system_error>
#include <unistd.h>

struct ExitInfo {
    bool signalled;
    int code;
};

template <class F>
ExitInfo run_in_child(F f) {
    const pid_t pid = ::fork();
    if (pid < 0) throw std::system_error(errno, std::generic_category(), "fork");
    if (pid == 0) {
        int code = 125;
        try {
            code = f();
        } catch (...) {
        }
        ::_exit(code);  // not exit: the handlers and stdio buffers belong to the parent
    }
    int status = 0;
    while (::waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) throw std::system_error(errno, std::generic_category(), "waitpid");
    }
    if (WIFSIGNALED(status)) return {true, WTERMSIG(status)};
    return {false, WEXITSTATUS(status)};
}
