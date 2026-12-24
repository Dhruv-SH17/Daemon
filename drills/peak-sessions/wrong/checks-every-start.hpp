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
    Peak best{0, 0};
    for (const Session& a : sessions) {
        int open = 0;
        for (const Session& b : sessions) open += b.start <= a.start && a.start < b.end;
        if (open > best.count || (open == best.count && a.start < best.time)) best = {open, a.start};
    }
    return best;
}
