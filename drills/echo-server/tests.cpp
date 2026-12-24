#include "solution.hpp"
#include "harness.hpp"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <thread>

static int connect_to(std::uint16_t port) {
    const int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    timeval limit{2, 0};  // so that a missing reply is a clear failure
    ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof limit);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = htons(port);
    CHECK_MSG(::connect(fd, reinterpret_cast<sockaddr*>(&a), sizeof a) == 0, "couldn't connect to the port returned");
    return fd;
}
static std::string read_exactly(int fd, std::size_t n) {
    std::string s(n, '\0');
    std::size_t got = 0;
    while (got < n) {
        const ssize_t r = ::recv(fd, s.data() + got, n - got, 0);
        if (r <= 0) break;
        got += static_cast<std::size_t>(r);
    }
    s.resize(got);
    return s;
}
static void expect_end(int fd) {
    char c;
    CHECK_MSG(::recv(fd, &c, 1, 0) == 0, "the server should have closed the connection");
}
static int start(std::uint16_t& port) {
    const int listener = listen_on_loopback(port);
    CHECK(listener >= 0);
    CHECK(port != 0);
    return listener;
}

SAMPLE("ping, then ping again") {
    std::uint16_t port = 0;
    const int listener = start(port);
    std::thread server([&] { serve_one(listener); });
    const int fd = connect_to(port);
    CHECK_EQ(::send(fd, "ping", 4, 0), 4);
    CHECK_EQ(read_exactly(fd, 4), std::string("ping"));
    CHECK_EQ(::send(fd, "again", 5, 0), 5);
    CHECK_EQ(read_exactly(fd, 5), std::string("again"));
    ::shutdown(fd, SHUT_WR);
    expect_end(fd);
    server.join();
    ::close(fd);
    ::close(listener);
}

SAMPLE("it listens on the loopback address only") {
    std::uint16_t port = 0;
    const int listener = start(port);
    sockaddr_in a{};
    socklen_t len = sizeof a;
    CHECK_EQ(::getsockname(listener, reinterpret_cast<sockaddr*>(&a), &len), 0);
    CHECK_EQ(ntohl(a.sin_addr.s_addr), 0x7f000001u);
    CHECK_EQ(ntohs(a.sin_port), port);
    ::close(listener);
}

TEST("a client that sends nothing, then another client") {
    std::uint16_t port = 0;
    const int listener = start(port);
    std::thread server([&] { serve_one(listener); serve_one(listener); });
    const int first = connect_to(port);
    ::shutdown(first, SHUT_WR);
    expect_end(first);
    const int second = connect_to(port);
    CHECK_EQ(::send(second, "x", 1, 0), 1);
    CHECK_EQ(read_exactly(second, 1), std::string("x"));
    ::close(second);
    server.join();
    ::close(first);
    ::close(listener);
}

TEST("two megabytes, including zero bytes") {
    std::uint16_t port = 0;
    const int listener = start(port);
    std::thread server([&] { serve_one(listener); });
    const int fd = connect_to(port);
    std::string data(2 << 20, '\0');
    for (std::size_t i = 0; i < data.size(); ++i) data[i] = static_cast<char>(i * 7 + i / 255);
    std::thread writer([&] {
        for (std::size_t sent = 0; sent < data.size();) {
            const ssize_t n = ::send(fd, data.data() + sent, data.size() - sent, MSG_NOSIGNAL);
            CHECK(n > 0);
            sent += static_cast<std::size_t>(n);
        }
        ::shutdown(fd, SHUT_WR);
    });
    const std::string back = read_exactly(fd, data.size());
    CHECK_EQ(back.size(), data.size());
    CHECK(back == data);
    expect_end(fd);
    writer.join();
    server.join();
    ::close(fd);
    ::close(listener);
}

TEST("a client that resets the connection doesn't end the server") {
    std::uint16_t port = 0;
    const int listener = start(port);
    std::thread server([&] { for (int i = 0; i < 20; ++i) serve_one(listener); });
    for (int i = 0; i < 20; ++i) {
        const int fd = connect_to(port);
        const std::string data(200'000, 'z');
        CHECK(::send(fd, data.data(), data.size(), MSG_NOSIGNAL | MSG_DONTWAIT) > 0);
        linger abort{1, 0};  // close with a reset
        ::setsockopt(fd, SOL_SOCKET, SO_LINGER, &abort, sizeof abort);
        ::close(fd);
    }
    server.join();
    ::close(listener);
}

TEST("no descriptors are leaked") {
    std::uint16_t port = 0;
    const int before = ::dup(0);
    ::close(before);
    const int listener = start(port);
    std::thread server([&] { for (int i = 0; i < 10; ++i) serve_one(listener); });
    for (int i = 0; i < 10; ++i) {
        const int fd = connect_to(port);
        ::close(fd);
    }
    server.join();
    ::close(listener);
    const int after = ::dup(0);  // always the lowest free number
    ::close(after);
    CHECK_EQ(after, before);
}
