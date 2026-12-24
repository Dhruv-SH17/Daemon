#pragma once
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

struct Target {
    std::string name;
    std::vector<std::string> deps;
    std::int64_t mtime;
};

inline std::vector<std::string> rebuild_list(const std::vector<Target>& targets) {
    (void)targets;  // TODO
    return {};
}
