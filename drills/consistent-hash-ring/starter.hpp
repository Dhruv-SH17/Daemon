#pragma once
#include <stdexcept>
#include <string>
#include <string_view>

class HashRing {
public:
    explicit HashRing(int points_per_server = 200) {
        (void)points_per_server;  // TODO
    }
    void add(const std::string& server) {
        (void)server;  // TODO
    }
    void remove(const std::string& server) {
        (void)server;  // TODO
    }
    const std::string& owner(std::string_view key) const {
        (void)key;  // TODO
        static const std::string none;
        return none;
    }
};
