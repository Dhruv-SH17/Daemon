#pragma once
#include <array>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <fcntl.h>
#include <optional>
#include <span>
#include <sys/epoll.h>
#include <system_error>
#include <unistd.h>
#include <unordered_map>
#include <vector>

enum class CloseReason { eof, truncated, oversized, error };

class FrameReader {
public:
    explicit FrameReader(std::size_t max_frame)
        : max_frame_(max_frame), chunk_(64 * 1024), epoll_fd_(::epoll_create1(EPOLL_CLOEXEC)) {
        if (epoll_fd_ < 0) throw std::system_error(errno, std::generic_category(), "epoll_create1");
    }

    ~FrameReader() {
        for (const auto& [fd, pending] : pending_) ::close(fd);
        ::close(epoll_fd_);
    }

    FrameReader(const FrameReader&) = delete;
    FrameReader& operator=(const FrameReader&) = delete;

    bool add(int fd) {
        const int flags = ::fcntl(fd, F_GETFL);
        if (flags < 0 || ::fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) return false;
        const auto [it, inserted] = pending_.try_emplace(fd);
        if (!inserted) return false;

        epoll_event event{};
        event.events = EPOLLIN | EPOLLET;  // EPOLLHUP and EPOLLERR are always reported
        event.data.fd = fd;
        if (::epoll_ctl(epoll_fd_, EPOLL_CTL_ADD, fd, &event) < 0) {
            pending_.erase(it);
            return false;
        }
        return true;  // if data is already waiting, the first epoll_wait reports it
    }

    template <class Handler>
    std::size_t poll_once(int timeout_ms, Handler& handler) {
        std::array<epoll_event, 64> events;
        const int n = ::epoll_wait(epoll_fd_, events.data(), static_cast<int>(events.size()), timeout_ms);
        if (n < 0) {
            if (errno == EINTR) return 0;
            throw std::system_error(errno, std::generic_category(), "epoll_wait");
        }
        for (int i = 0; i < n; ++i) {
            const int fd = events[static_cast<std::size_t>(i)].data.fd;
            const auto it = pending_.find(fd);
            const bool hung_up = events[static_cast<std::size_t>(i)].events & EPOLLHUP;
            if (const auto reason = hung_up ? std::optional(CloseReason::eof) : drain(fd, it->second, handler)) {
                pending_.erase(it);
                ::close(fd);  // also removes it from epoll, as no duplicate of it exists
                handler.on_close(fd, *reason);
            }
        }
        return static_cast<std::size_t>(n);
    }

private:
    static constexpr std::size_t kHeader = 4;
    using Buffer = std::vector<std::byte>;

    // Reads until there's nothing left. Returns a reason if the connection is finished.
    template <class Handler>
    std::optional<CloseReason> drain(int fd, Buffer& pending, Handler& handler) {
        for (;;) {
            const ssize_t n = ::read(fd, chunk_.data(), chunk_.size());
            if (n > 0) {
                pending.insert(pending.end(), chunk_.begin(), chunk_.begin() + n);
                if (!parse(fd, pending, handler)) return CloseReason::oversized;
            } else if (n == 0) {
                return pending.empty() ? CloseReason::eof : CloseReason::truncated;
            } else if (errno == EAGAIN || errno == EWOULDBLOCK) {
                return std::nullopt;  // drained: the next arrival triggers a new event
            } else if (errno != EINTR) {
                return CloseReason::error;
            }
        }
    }

    // Delivers every complete frame and keeps the rest. Returns false if a header is over the limit.
    template <class Handler>
    bool parse(int fd, Buffer& pending, Handler& handler) {
        std::span<const std::byte> rest(pending);
        while (rest.size() >= kHeader) {
            std::uint32_t length = 0;
            for (std::size_t i = 0; i < kHeader; ++i) length = length << 8 | std::to_integer<std::uint32_t>(rest[i]);
            if (length > max_frame_) return false;
            if (rest.size() - kHeader < length) break;
            handler.on_frame(fd, rest.subspan(kHeader, length));
            rest = rest.subspan(kHeader + length);
        }
        pending.erase(pending.begin(), pending.end() - static_cast<std::ptrdiff_t>(rest.size()));
        return true;
    }

    std::size_t max_frame_;
    std::unordered_map<int, Buffer> pending_;  // unparsed bytes for each descriptor we own
    Buffer chunk_;                             // shared read buffer
    int epoll_fd_;                             // last, so nothing can throw after it's created
};
