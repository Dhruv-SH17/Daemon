#pragma once
#include <map>
#include <string>
#include <vector>

struct Cost {
    int self = 0;
    int total = 0;
};

inline std::map<std::string, Cost> costs(const std::vector<std::string>& samples) {
    (void)samples;  // TODO
    return {};
}
