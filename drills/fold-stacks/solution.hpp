#pragma once
#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

struct Cost {
    int self = 0;
    int total = 0;
};

inline std::map<std::string, Cost> costs(const std::vector<std::string>& samples) {
    std::map<std::string, Cost> out;
    std::map<std::string, std::size_t, std::less<>> last_seen;  // function -> number of the last sample with it
    std::size_t number = 0;
    for (const std::string& sample : samples) {
        ++number;
        std::string_view rest = sample;
        while (true) {
            const std::size_t end = rest.find(';');
            const std::string name(rest.substr(0, end));
            Cost& c = out[name];
            if (std::size_t& seen = last_seen[name]; seen != number) {
                seen = number;
                ++c.total;
            }
            if (end == std::string_view::npos) {
                ++c.self;
                break;
            }
            rest.remove_prefix(end + 1);
        }
    }
    return out;
}
