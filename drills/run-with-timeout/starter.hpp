#pragma once
#include <string>
#include <vector>

struct Outcome {
    bool timed_out;
    int status;
};

inline Outcome run_with_timeout(const std::vector<std::string>& argv, int timeout_ms) {
    (void)argv, (void)timeout_ms;  // TODO
    return {false, -1};
}
