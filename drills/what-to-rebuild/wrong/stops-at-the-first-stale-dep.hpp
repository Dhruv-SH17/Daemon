#pragma once
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

struct Target {
    std::string name;
    std::vector<std::string> deps;
    std::int64_t mtime;
};

inline std::vector<std::string> rebuild_list(const std::vector<Target>& targets) {
    enum class State { New, InProgress, Fresh, Stale };
    std::unordered_map<std::string_view, std::size_t> index;
    for (std::size_t i = 0; i < targets.size(); ++i) index[targets[i].name] = i;

    std::vector<State> state(targets.size(), State::New);
    std::vector<std::string> out;

    // Settles a target after its deps, and returns whether it's stale.
    auto visit = [&](auto& self, std::size_t i) -> bool {
        if (state[i] == State::InProgress) throw std::runtime_error("dependency cycle at " + targets[i].name);
        if (state[i] != State::New) return state[i] == State::Stale;
        state[i] = State::InProgress;
        const Target& t = targets[i];
        bool stale = !t.deps.empty() && t.mtime < 0;
        for (const std::string& name : t.deps) {
            const std::size_t d = index.at(name);
            if (self(self, d) || targets[d].mtime > t.mtime) { stale = true; break; }
        }
        state[i] = stale ? State::Stale : State::Fresh;
        if (stale) out.push_back(t.name);
        return stale;
    };
    for (std::size_t i = 0; i < targets.size(); ++i) visit(visit, i);
    return out;
}
