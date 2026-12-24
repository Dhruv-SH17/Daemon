#pragma once
#include <string>
#include <vector>

struct Output {
    std::string text;
    int status;
};

inline Output capture(const std::vector<std::string>& argv) {
    (void)argv;  // TODO
    return {"", -1};
}
