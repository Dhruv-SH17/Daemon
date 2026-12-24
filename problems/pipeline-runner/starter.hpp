#pragma once
#include <string>
#include <string_view>
#include <vector>

struct PipelineResult {
    std::string output;
    std::vector<int> statuses;
};

inline PipelineResult run_pipeline(const std::vector<std::vector<std::string>>& commands, std::string_view input) {
    (void)commands, (void)input;  // TODO
    return {};
}
