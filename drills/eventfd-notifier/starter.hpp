#pragma once
#include <sys/eventfd.h>
#include <unistd.h>

class Notifier {
public:
    Notifier() {
        // TODO
    }
    ~Notifier() {
        // TODO
    }
    Notifier(const Notifier&) = delete;
    Notifier& operator=(const Notifier&) = delete;

    int fd() const { return fd_; }
    void notify() {
        // TODO
    }
    bool consume() {
        return false;  // TODO
    }

private:
    int fd_ = -1;
};
