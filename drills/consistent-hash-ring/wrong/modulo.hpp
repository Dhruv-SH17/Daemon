#pragma once
#include <functional>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>

class HashRing {
public:
    explicit HashRing(int = 200) {}
    void add(const std::string& server) { servers_.insert(server); }
    void remove(const std::string& server) { servers_.erase(server); }
    const std::string& owner(std::string_view key) const {
        if (servers_.empty()) throw std::runtime_error("no servers");
        auto it = servers_.begin();
        std::advance(it, static_cast<long>(std::hash<std::string_view>{}(key) % servers_.size()));
        return *it;
    }

private:
    std::set<std::string> servers_;
};
