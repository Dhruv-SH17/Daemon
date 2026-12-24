#pragma once
#include <csignal>
#include <initializer_list>
#include <optional>
#include <sys/signalfd.h>
#include <unistd.h>

struct Received {
    int signal;
    int sender;
};

class SignalReader {
public:
    explicit SignalReader(std::initializer_list<int> signals) {
        (void)signals;  // TODO
    }
    ~SignalReader() {
        // TODO
    }
    SignalReader(const SignalReader&) = delete;
    SignalReader& operator=(const SignalReader&) = delete;

    int fd() const { return fd_; }
    std::optional<Received> next() {
        return std::nullopt;  // TODO
    }

private:
    int fd_ = -1;
};
