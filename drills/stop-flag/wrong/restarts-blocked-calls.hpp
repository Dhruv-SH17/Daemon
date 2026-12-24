#pragma once
#include <atomic>
#include <csignal>
#include <initializer_list>
#include <utility>
#include <vector>

class StopOnSignal {
public:
    explicit StopOnSignal(std::initializer_list<int> signals) {
        first_.store(0);
        struct sigaction action {};
        action.sa_handler = &on_signal;
        sigemptyset(&action.sa_mask);
        action.sa_flags = SA_RESTART;  // no SA_RESTART: blocked calls must return EINTR
        for (int s : signals) {
            struct sigaction old {};
            ::sigaction(s, &action, &old);
            old_.emplace_back(s, old);
        }
    }
    ~StopOnSignal() {
        // In reverse, in case a signal was listed twice.
        for (auto it = old_.rbegin(); it != old_.rend(); ++it) ::sigaction(it->first, &it->second, nullptr);
    }
    StopOnSignal(const StopOnSignal&) = delete;
    StopOnSignal& operator=(const StopOnSignal&) = delete;

    bool stopped() const { return signal_number() != 0; }
    int signal_number() const { return first_.load(); }

private:
    static void on_signal(int s) {
        int none = 0;
        first_.compare_exchange_strong(none, s);  // keep the first one
    }

    static inline std::atomic<int> first_{0};
    static_assert(std::atomic<int>::is_always_lock_free, "a handler may only use lock-free atomics");

    std::vector<std::pair<int, struct sigaction>> old_;
};
