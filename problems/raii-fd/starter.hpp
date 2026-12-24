#pragma once
#include <unistd.h>
#include <utility>

class UniqueFd {
public:
    UniqueFd() noexcept = default;

    explicit UniqueFd(int fd) noexcept {
        // TODO
        (void)fd;
    }

    ~UniqueFd() {
        // TODO
    }

    UniqueFd(UniqueFd&& other) noexcept {
        // TODO
        (void)other;
    }

    UniqueFd& operator=(UniqueFd&& other) noexcept {
        // TODO
        (void)other;
        return *this;
    }

    // The descriptor, or -1 if there is none.
    int get() const noexcept {
        // TODO
        return -1;
    }

    explicit operator bool() const noexcept {
        // TODO
        return false;
    }

    // Gives up ownership without closing.
    int release() noexcept {
        // TODO
        return -1;
    }

    // Closes the current descriptor, then owns fd.
    void reset(int fd = -1) noexcept {
        // TODO
        (void)fd;
    }

    void swap(UniqueFd& other) noexcept {
        // TODO
        (void)other;
    }

private:
    // TODO: state
};
