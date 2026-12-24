#pragma once
#include <cerrno>
#include <csignal>
#include <initializer_list>
#include <optional>
#include <sys/signalfd.h>
#include <system_error>
#include <unistd.h>

struct Received {
    int signal;
    int sender;
};

class SignalReader {
public:
    explicit SignalReader(std::initializer_list<int> signals) {
        sigset_t set;
        sigemptyset(&set);
        for (int s : signals) sigaddset(&set, s);
        // Blocked signals stay pending, and that's what the descriptor reads.
        const int blocked = ::pthread_sigmask(SIG_BLOCK, &set, &old_);
        if (blocked != 0) throw std::system_error(blocked, std::generic_category(), "pthread_sigmask");
        fd_ = ::signalfd(-1, &set, SFD_NONBLOCK | SFD_CLOEXEC);
        if (fd_ < 0) {
            const int error = errno;
            ::pthread_sigmask(SIG_SETMASK, &old_, nullptr);
            throw std::system_error(error, std::generic_category(), "signalfd");
        }
    }
    ~SignalReader() {
        while (next()) {}  // otherwise they'd be delivered as soon as they're unblocked
        ::close(fd_);
        sigemptyset(&old_);
        ::pthread_sigmask(SIG_SETMASK, &old_, nullptr);
    }
    SignalReader(const SignalReader&) = delete;
    SignalReader& operator=(const SignalReader&) = delete;

    int fd() const { return fd_; }

    std::optional<Received> next() {
        signalfd_siginfo info;
        if (::read(fd_, &info, sizeof info) != sizeof info) return std::nullopt;
        return Received{static_cast<int>(info.ssi_signo), static_cast<int>(info.ssi_pid)};
    }

private:
    int fd_ = -1;
    sigset_t old_;
};
