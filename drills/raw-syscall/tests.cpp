#include "solution.hpp"
#include "harness.hpp"
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/syscall.h>

SAMPLE("no arguments, then an error") {
    CHECK_EQ(raw_syscall(SYS_getpid), static_cast<long>(::getpid()));
    CHECK_EQ(raw_syscall(SYS_close, -1), static_cast<long>(-EBADF));
}

SAMPLE("to_errno follows the C convention") {
    errno = 0;
    CHECK_EQ(to_errno(-EBADF), -1L);
    CHECK_EQ(errno, EBADF);
    errno = 0;
    CHECK_EQ(to_errno(42), 42L);
    CHECK_EQ(errno, 0);
}

TEST("raw_syscall leaves errno alone") {
    errno = ENOTTY;
    raw_syscall(SYS_close, -1);
    CHECK_EQ(errno, ENOTTY);
}

TEST("three arguments: write and read through a pipe") {
    int fds[2];
    CHECK_EQ(::pipe(fds), 0);
    char out[6] = "hello", in[6] = {};
    CHECK_EQ(raw_syscall(SYS_write, fds[1], reinterpret_cast<long>(out), 5), 5L);
    CHECK_EQ(raw_syscall(SYS_read, fds[0], reinterpret_cast<long>(in), 6), 5L);
    CHECK_EQ(std::string(in), std::string("hello"));
    ::close(fds[0]);
    ::close(fds[1]);
}

TEST("the fourth argument: pread at an offset") {
    const int fd = ::memfd_create("t", MFD_CLOEXEC);
    CHECK_EQ(::write(fd, "0123456789", 10), 10);
    char in[4] = {};
    CHECK_EQ(raw_syscall(SYS_pread64, fd, reinterpret_cast<long>(in), 3, 6), 3L);
    CHECK_EQ(std::string(in), std::string("678"));
    ::close(fd);
}

TEST("six arguments: map the second page of a file") {
    const int fd = ::memfd_create("t", MFD_CLOEXEC);
    CHECK_EQ(::ftruncate(fd, 8192), 0);
    CHECK_EQ(::pwrite(fd, "Z", 1, 4096), 1);
    const long p = raw_syscall(SYS_mmap, 0, 4096, PROT_READ, MAP_PRIVATE, fd, 4096);
    CHECK_EQ(to_errno(p), p);
    CHECK_EQ(*reinterpret_cast<const char*>(p), 'Z');
    ::munmap(reinterpret_cast<void*>(p), 4096);
    ::close(fd);
}

TEST("only -4095 to -1 are errors") {
    errno = 0;
    CHECK_EQ(to_errno(-4096), -4096L);
    CHECK_EQ(to_errno(-140737488355328L), -140737488355328L);
    CHECK_EQ(to_errno(0), 0L);
    CHECK_EQ(errno, 0);
    CHECK_EQ(to_errno(-4095), -1L);
    CHECK_EQ(errno, 4095);
    CHECK_EQ(to_errno(-1), -1L);
    CHECK_EQ(errno, EPERM);
}
