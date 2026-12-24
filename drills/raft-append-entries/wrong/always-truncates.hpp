#pragma once
#include <algorithm>
#include <cstddef>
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
        if (m.term < term_) return false;
        term_ = m.term;

        if (m.prev_index > log_.size()) return false;
        if (m.prev_index > 0 && log_[m.prev_index - 1].term != m.prev_term) return false;

        log_.resize(m.prev_index);
        for (std::size_t i = 0; i < m.entries.size(); ++i) {
            const std::size_t at = m.prev_index + i;  // position in log_, counted from 0
            if (at < log_.size()) {
                if (log_[at].term == m.entries[i].term) continue;  // already have it
                log_.resize(at);                                   // conflict: drop it and the rest
            }
            log_.push_back(m.entries[i]);
        }
        // Only entries covered by this message are known to match the leader's.
        commit_ = std::max(commit_, std::min<std::uint64_t>(m.leader_commit, m.prev_index + m.entries.size()));
        return true;
    }

    std::uint64_t term() const { return term_; }
    std::uint64_t commit_index() const { return commit_; }
    const std::vector<Entry>& log() const { return log_; }

private:
    std::uint64_t term_ = 0;
    std::uint64_t commit_ = 0;
    std::vector<Entry> log_;
};
