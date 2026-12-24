#pragma once
#include <csignal>
#include <initializer_list>

class StopOnSignal {
public:
    explicit StopOnSignal(std::initializer_list<int> signals) {
        (void)signals;  // TODO
    }
    ~StopOnSignal() {
        // TODO
    }
    StopOnSignal(const StopOnSignal&) = delete;
    StopOnSignal& operator=(const StopOnSignal&) = delete;

    bool stopped() const { return signal_number() != 0; }
    int signal_number() const { return 0; }  // TODO
};
