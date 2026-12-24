#pragma once
#include <cstddef>
#include <vector>

enum class State { Modified, Exclusive, Shared, Invalid };

class MesiLine {
public:
    explicit MesiLine(int cores) : states_(static_cast<std::size_t>(cores), State::Invalid) {}

    void read(int core) {
        State& mine = states_[static_cast<std::size_t>(core)];
        if (mine != State::Invalid) return;
        bool shared = false;
        for (State& s : states_) {
            if (s == State::Invalid) continue;
            change(s, State::Shared);
            shared = true;
        }
        mine = shared ? State::Shared : State::Exclusive;
    }

    void write(int core) {
        State& mine = states_[static_cast<std::size_t>(core)];
        for (State& s : states_) {
            if (&s == &mine || s == State::Invalid) continue;
            change(s, State::Invalid);
            ++invalidations_;
        }
        mine = State::Modified;
    }

    void evict(int core) { change(states_[static_cast<std::size_t>(core)], State::Invalid); }

    State state(int core) const { return states_[static_cast<std::size_t>(core)]; }
    int writebacks() const { return writebacks_; }
    int invalidations() const { return invalidations_; }

private:
    // Every way of losing Modified goes through here, so no write-back can be missed.
    void change(State& s, State to) {
        if (s == State::Modified) ++writebacks_;
        s = to;
    }

    std::vector<State> states_;
    int writebacks_ = 0, invalidations_ = 0;
};
