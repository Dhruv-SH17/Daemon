#pragma once
#include <cstddef>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>

class HashRing {
public:
    explicit HashRing(int points_per_server = 200) : points_(points_per_server > 0 ? 1 : 0) {}

    void add(const std::string& server) {
        for (int i = 0; i < points_; ++i) ring_.emplace(point(server, i), server);
    }

    void remove(const std::string& server) {
        for (int i = 0; i < points_; ++i) ring_.erase(point(server, i));
    }

    const std::string& owner(std::string_view key) const {
        if (ring_.empty()) throw std::runtime_error("no servers");
        auto it = ring_.lower_bound(std::hash<std::string_view>{}(key));
        if (it == ring_.end()) it = ring_.begin();  // wrap around the circle
        return it->second;
    }

private:
    static std::size_t point(const std::string& server, int i) {
        return std::hash<std::string>{}(server + '#' + std::to_string(i));
    }

    int points_;
    std::map<std::size_t, std::string> ring_;  // position on the circle -> server
};
