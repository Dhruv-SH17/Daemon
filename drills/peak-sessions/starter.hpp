#pragma once
#include <cstdint>
#include <vector>

struct Session { std::int64_t start, end; };

struct Peak {
    int count;
    std::int64_t time;
    bool operator==(const Peak&) const = default;
};

inline Peak peak_sessions(const std::vector<Session>& sessions) {
    (void)sessions;  // TODO
    return {-1, 0};
}
