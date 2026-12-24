#pragma once
#include <atomic>
#include <string>
#include <utility>

class Mailbox {
public:
    void send(std::string s) {
        (void)s;  // TODO
    }

    bool try_receive(std::string& out) {
        (void)out;  // TODO
        return false;
    }
};
