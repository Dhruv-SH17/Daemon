#pragma once
#include <deque>
#include <map>
#include <utility>

using Memory = std::map<char, int>;  // shared by all cores; a missing variable is 0

class Core {
public:
    explicit Core(Memory& shared) : memory_(shared) {}

    void store(char var, int value) { buffer_.emplace_back(var, value); }

    int load(char var) const {
        // Store-to-load forwarding: the newest matching store wins, so search from the back.
        for (auto it = buffer_.rbegin(); it != buffer_.rend(); ++it)
            if (it->first == var) return it->second;
        return read_memory(var);
    }

    bool drain_one() {
        if (buffer_.empty()) return false;
        const auto [var, value] = buffer_.front();  // oldest first: x86-64 keeps stores in order
        buffer_.pop_front();
        memory_[var] = value;
        return true;
    }

    void fence() {
        while (drain_one()) {}
    }

    int exchange(char var, int value) {
        fence();
        const int old = read_memory(var);
        memory_[var] = value;
        return old;
    }

private:
    int read_memory(char var) const {
        const auto it = memory_.find(var);
        return it == memory_.end() ? 0 : it->second;
    }

    Memory& memory_;
    std::deque<std::pair<char, int>> buffer_;
};
