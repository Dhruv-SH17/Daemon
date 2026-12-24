#include "solution.hpp"
#include "harness.hpp"
#include <cerrno>
#include <fcntl.h>
#include <sys/syscall.h>
#include <type_traits>
#include <utility>
#include <vector>

// Replaces libc's close, so each test can see every call.
static int g_calls = 0, g_bad = 0, g_last_bad = -1;
static bool g_interrupt = false;
extern "C" int close(int fd) {
    ++g_calls;
    const long r = ::syscall(SYS_close, fd);
    if (r != 0) {
        ++g_bad;
        g_last_bad = fd;
    }
    if (g_interrupt && r == 0) {
        errno = EINTR;
        return -1;
    }
    return static_cast<int>(r);
}

static int open_fd() {
    const int fd = ::open("/dev/null", O_RDONLY | O_CLOEXEC);
    CHECK_MSG(fd >= 0, "the test could not open /dev/null");
    return fd;
}
static bool is_open(int fd) { return ::fcntl(fd, F_GETFD) != -1; }

#define CHECK_CLOSES(n)                                                                       \
    do {                                                                                      \
        CHECK_MSG(g_bad == 0, "close was called on descriptor " + std::to_string(g_last_bad) + \
                                  ", which wasn't open");                                     \
        CHECK_MSG(g_calls == (n), "expected " + std::to_string(n) + " calls to close so far, got " + \
                                      std::to_string(g_calls));                               \
    } while (0)

SAMPLE("closes the descriptor when it's destroyed") {
    const int fd = open_fd();
    {
        UniqueFd a(fd);
        CHECK_EQ(a.get(), fd);
        CHECK(static_cast<bool>(a));
        CHECK(is_open(fd));
    }
    CHECK(!is_open(fd));
    CHECK_CLOSES(1);
}

SAMPLE("moving transfers ownership, and reset closes") {
    const int fd = open_fd();
    UniqueFd a(fd);
    UniqueFd b = std::move(a);
    CHECK_EQ(a.get(), -1);
    CHECK(!a);
    CHECK_EQ(b.get(), fd);
    CHECK_CLOSES(0);
    b.reset();
    CHECK_EQ(b.get(), -1);
    CHECK(!is_open(fd));
    CHECK_CLOSES(1);
}

SAMPLE("an empty object never calls close") {
    {
        UniqueFd a;
        UniqueFd b(-1);
        UniqueFd c(-7);
        CHECK_EQ(a.get(), -1);
        CHECK_EQ(c.get(), -1);
        CHECK(!c);
        CHECK_EQ(a.release(), -1);
        a.reset();
        a.reset(-5);
        CHECK_EQ(a.get(), -1);
        a = std::move(b);
    }
    CHECK_CLOSES(0);
}

TEST("copying is disabled, and the moves are noexcept") {
    CHECK(!std::is_copy_constructible_v<UniqueFd>);
    CHECK(!std::is_copy_assignable_v<UniqueFd>);
    CHECK(std::is_nothrow_move_constructible_v<UniqueFd>);
    CHECK(std::is_nothrow_move_assignable_v<UniqueFd>);
    CHECK(!std::is_convertible_v<int, UniqueFd>);
    CHECK(!std::is_convertible_v<UniqueFd, int>);
}

TEST("descriptor 0 is owned and closed like any other") {
    ::syscall(SYS_close, 0);
    CHECK_EQ(open_fd(), 0);
    {
        UniqueFd a(0);
        CHECK(static_cast<bool>(a));
        CHECK_EQ(a.get(), 0);
        UniqueFd b;
        b = std::move(a);
        CHECK_EQ(b.get(), 0);
        CHECK_EQ(a.get(), -1);
    }
    CHECK_MSG(!is_open(0), "descriptor 0 was never closed");
    CHECK_CLOSES(1);
}

TEST("move assignment closes the old descriptor straight away") {
    const int x = open_fd(), y = open_fd();
    UniqueFd a(x), b(y);
    a = std::move(b);
    CHECK_EQ(a.get(), y);
    CHECK_EQ(b.get(), -1);
    CHECK_MSG(!is_open(x), "the target's old descriptor is still open after move assignment");
    CHECK(is_open(y));
    CHECK_CLOSES(1);
}

TEST("self-move and self-swap change nothing") {
    const int fd = open_fd();
    {
        UniqueFd a(fd);
        UniqueFd& alias = a;
        a = std::move(alias);
        CHECK_EQ(a.get(), fd);
        a.swap(alias);
        CHECK_EQ(a.get(), fd);
        CHECK(is_open(fd));
        CHECK_CLOSES(0);
    }
    CHECK_CLOSES(1);
}

TEST("release gives up ownership without closing") {
    const int fd = open_fd();
    {
        UniqueFd a(fd);
        CHECK_EQ(a.release(), fd);
        CHECK_EQ(a.get(), -1);
        CHECK_EQ(a.release(), -1);
    }
    CHECK(is_open(fd));
    CHECK_CLOSES(0);
}

TEST("reset replaces the descriptor, and ignores the one it already owns") {
    const int x = open_fd(), y = open_fd();
    {
        UniqueFd a(x);
        a.reset(x);
        CHECK_EQ(a.get(), x);
        CHECK(is_open(x));
        CHECK_CLOSES(0);
        a.reset(y);
        CHECK_EQ(a.get(), y);
        CHECK(!is_open(x));
        CHECK(is_open(y));
        CHECK_CLOSES(1);
        a.reset(-9);
        CHECK_EQ(a.get(), -1);
        CHECK_CLOSES(2);
    }
    CHECK_CLOSES(2);
}

TEST("swap exchanges descriptors without closing") {
    const int x = open_fd(), y = open_fd();
    UniqueFd a(x), b(y), empty;
    a.swap(b);
    CHECK_EQ(a.get(), y);
    CHECK_EQ(b.get(), x);
    a.swap(empty);
    CHECK_EQ(a.get(), -1);
    CHECK_EQ(empty.get(), y);
    CHECK_CLOSES(0);
}

TEST("close is not retried after EINTR") {
    const int fd = open_fd();
    g_interrupt = true;
    { UniqueFd a(fd); }
    g_interrupt = false;
    CHECK_CLOSES(1);
}

TEST("works in a growing vector") {
    {
        std::vector<UniqueFd> v;
        for (int i = 0; i < 20; ++i) v.push_back(UniqueFd(open_fd()));
        CHECK_CLOSES(0);
        v.erase(v.begin());
        CHECK_CLOSES(1);
        for (const auto& fd : v) CHECK(is_open(fd.get()));
    }
    CHECK_CLOSES(20);
}
