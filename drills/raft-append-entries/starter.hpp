#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct Entry { std::uint64_t term; std::string command; };

struct AppendEntries {
    std::uint64_t term;
    std::uint64_t prev_index;
    std::uint64_t prev_term;
    std::vector<Entry> entries;
    std::uint64_t leader_commit;
};

class Follower {
public:
    bool append(const AppendEntries& m) {
        (void)m;  // TODO
        return false;
    }

    std::uint64_t term() const { return term_; }
    std::uint64_t commit_index() const { return commit_; }
    const std::vector<Entry>& log() const { return log_; }

private:
    std::uint64_t term_ = 0;
    std::uint64_t commit_ = 0;
    std::vector<Entry> log_;
};
