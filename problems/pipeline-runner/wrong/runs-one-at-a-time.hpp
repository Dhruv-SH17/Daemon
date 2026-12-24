#pragma once
#include <cerrno>
#include <csignal>
#include <cstddef>
#include <ctime>
#include <fcntl.h>
#include <poll.h>
#include <string>
#include <string_view>
#include <sys/types.h>
#include <sys/wait.h>
#include <system_error>
#include <unistd.h>
#include <utility>
#include <vector>

struct PipelineResult {
    std::string output;
    std::vector<int> statuses;
};

namespace pipeline_detail {

class Fd {
public:
    explicit Fd(int fd = -1) : fd_(fd) {}
    Fd(Fd&& o) noexcept : fd_(std::exchange(o.fd_, -1)) {}
    Fd& operator=(Fd&& o) noexcept {
        std::swap(fd_, o.fd_);
        return *this;
    }
    ~Fd() { reset(); }
    int get() const { return fd_; }
    bool open() const { return fd_ >= 0; }
    void reset() {
        if (fd_ >= 0) ::close(fd_);
        fd_ = -1;
    }

private:
    int fd_;
};

struct Pipe {
    Fd read, write;
};

inline Pipe make_pipe() {
    int fds[2];
    if (::pipe2(fds, O_CLOEXEC) != 0) throw std::system_error(errno, std::generic_category(), "pipe2");
    return {Fd(fds[0]), Fd(fds[1])};
}

inline void set_non_blocking(int fd) { ::fcntl(fd, F_SETFL, ::fcntl(fd, F_GETFL) | O_NONBLOCK); }

// Blocks SIGPIPE for this thread, and takes away any that we caused before unblocking it.
class SigpipeBlock {
public:
    SigpipeBlock() {
        sigemptyset(&set_);
        sigaddset(&set_, SIGPIPE);
        ::pthread_sigmask(SIG_BLOCK, &set_, &old_);
    }
    ~SigpipeBlock() {
        const timespec now{};
        while (::sigtimedwait(&set_, nullptr, &now) > 0 || errno == EINTR) {}
        ::pthread_sigmask(SIG_SETMASK, &old_, nullptr);
    }

private:
    sigset_t set_, old_;
};

inline pid_t start(const std::vector<std::string>& argv, int in, int out) {
    std::vector<char*> args;
    for (const std::string& a : argv) args.push_back(const_cast<char*>(a.c_str()));
    args.push_back(nullptr);

    const pid_t pid = ::fork();
    if (pid < 0) throw std::system_error(errno, std::generic_category(), "fork");
    if (pid == 0) {
        // dup2 clears close-on-exec on the copy. Every other pipe end closes itself at the exec.
        ::dup2(in, STDIN_FILENO);
        ::dup2(out, STDOUT_FILENO);
        ::execvp(args[0], args.data());
        ::_exit(127);
    }
    return pid;
}

// Writes the input and reads the output, whichever is possible, until the output ends.
inline std::string pump(Fd to, Fd from, std::string_view input) {
    set_non_blocking(to.get());
    set_non_blocking(from.get());
    if (input.empty()) to.reset();

    std::string output;
    char buffer[65536];
    while (from.open()) {
        pollfd fds[2] = {{from.get(), POLLIN, 0}, {to.get(), POLLOUT, 0}};  // poll ignores a descriptor of -1
        if (::poll(fds, 2, -1) < 0) continue;  // EINTR

        if (fds[1].revents) {
            const ssize_t n = ::write(to.get(), input.data(), input.size());
            if (n >= 0) input.remove_prefix(static_cast<std::size_t>(n));
            const bool gone = n < 0 && errno != EAGAIN && errno != EINTR;  // EPIPE: it stopped reading
            if (input.empty() || gone) to.reset();                         // gives it end of file
        }
        if (fds[0].revents) {
            const ssize_t n = ::read(from.get(), buffer, sizeof buffer);
            if (n > 0) output.append(buffer, static_cast<std::size_t>(n));
            else if (n == 0 || (errno != EAGAIN && errno != EINTR)) from.reset();
        }
    }
    return output;
}

}  // namespace pipeline_detail

inline PipelineResult run_pipeline(const std::vector<std::vector<std::string>>& commands, std::string_view input) {
    using namespace pipeline_detail;
    if (commands.size() > 1) {
        PipelineResult all;
        all.output = std::string(input);
        for (const auto& c : commands) {
            PipelineResult one = run_pipeline({c}, all.output);
            all.output = std::move(one.output);
            all.statuses.push_back(one.statuses[0]);
        }
        return all;
    }
    std::vector<pid_t> pids;
    Pipe first = make_pipe();
    Fd upstream = std::move(first.read);  // what the next program will read
    for (const auto& argv : commands) {
        Pipe next = make_pipe();
        pids.push_back(start(argv, upstream.get(), next.write.get()));
        upstream = std::move(next.read);
        // Our copies of this program's two ends are closed here, or nobody would ever see end of file.
    }

    PipelineResult result;
    {
        const SigpipeBlock block;  // after the forks, so the programs don't inherit it
        result.output = pump(std::move(first.write), std::move(upstream), input);
    }
    for (const pid_t pid : pids) {
        int status = 0;
        while (::waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
        result.statuses.push_back(WIFSIGNALED(status) ? 128 + WTERMSIG(status) : WEXITSTATUS(status));
    }
    return result;
}
