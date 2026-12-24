#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

class Cache {
public:
    struct Result { bool hit; bool writeback; };

    Cache(std::size_t size, std::size_t ways, std::size_t line)
        : ways_(ways), line_(line), sets_(size / (ways * line)), entries_(sets_ * ways) {}

    Result access(std::uint64_t addr, bool write) {
        const std::uint64_t line = addr / line_;
        Way* const set = &entries_[(line % sets_) * ways_];
        ++clock_;

        Way* victim = set;
        for (Way* w = set; w != set + ways_; ++w) {
            if (w->last_use != 0 && w->line == line) {
                w->last_use = clock_;
                w->dirty |= write;
                ++hits_;
                return {true, false};
            }
            if (w->last_use < victim->last_use) victim = w;  // an empty way has 0, so it wins
        }

        ++misses_;
        const bool writeback = victim->dirty;
        *victim = {line, clock_, writeback || write};
        return {false, writeback};
    }

    std::size_t hits() const { return hits_; }
    std::size_t misses() const { return misses_; }

private:
    struct Way {
        std::uint64_t line = 0;
        std::uint64_t last_use = 0;  // 0 means empty
        bool dirty = false;
    };

    std::size_t ways_, line_, sets_;
    std::vector<Way> entries_;
    std::uint64_t clock_ = 0;
    std::size_t hits_ = 0, misses_ = 0;
};
