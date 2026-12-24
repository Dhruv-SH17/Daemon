#pragma once
#include <cerrno>
#include <cstdint>
#include <functional>
#include <memory>
#include <sys/epoll.h>
#include <system_error>
#include <unistd.h>
#include <unordered_map>
#include <utility>

class EventLoop {
public:
    EventLoop() : ep_(::epoll_create1(EPOLL_CLOEXEC)) {
        if (ep_ < 0) throw std::system_error(errno, std::generic_category(), "epoll_create1");
    }
    ~EventLoop() { ::close(ep_); }
    EventLoop(const EventLoop&) = delete;
    EventLoop& operator=(const EventLoop&) = delete;

    bool add(int fd, std::function<void()> on_readable) {
        if (ids_.contains(fd)) return false;
        const auto id = static_cast<std::uint64_t>(fd);
        epoll_event ev{};
        ev.events = EPOLLIN;
        ev.data.u64 = id;  // not the fd: the kernel reuses those
        if (::epoll_ctl(ep_, EPOLL_CTL_ADD, fd, &ev) != 0) return false;
        ids_[fd] = id;
        callbacks_[id] = std::make_shared<std::function<void()>>(std::move(on_readable));
        return true;
    }

    bool remove(int fd) {
        const auto it = ids_.find(fd);
        if (it == ids_.end()) return false;
        ::epoll_ctl(ep_, EPOLL_CTL_DEL, fd, nullptr);
        callbacks_.erase(it->second);
        ids_.erase(it);
        return true;
    }

    int run_once(int timeout_ms) {
        epoll_event events[64];
        const int n = ::epoll_wait(ep_, events, 64, timeout_ms);
        int ran = 0;
        for (int i = 0; i < n; ++i) {
            const auto it = callbacks_.find(events[i].data.u64);
            if (it == callbacks_.end()) continue;  // removed by an earlier callback in this batch
            const auto callback = it->second;      // keeps it alive if it removes itself
            (*callback)();
            ++ran;
        }
        return ran;
    }

private:
    int ep_;
    std::uint64_t next_id_ = 0;
    std::unordered_map<int, std::uint64_t> ids_;  // fd -> registration
    std::unordered_map<std::uint64_t, std::shared_ptr<std::function<void()>>> callbacks_;
};
