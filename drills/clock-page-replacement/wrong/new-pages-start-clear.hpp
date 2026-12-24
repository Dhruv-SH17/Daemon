#pragma once
#include <cstddef>
#include <unordered_map>
#include <vector>

class ClockCache {
public:
    explicit ClockCache(int frames) : capacity_(static_cast<std::size_t>(frames)) { frames_.reserve(capacity_); }

    int access(int page) {
        if (const auto it = where_.find(page); it != where_.end()) {
            frames_[it->second].referenced = true;
            return -1;
        }
        if (frames_.size() < capacity_) {
            where_[page] = frames_.size();
            frames_.push_back({page, true});
            return -2;
        }
        while (frames_[hand_].referenced) {
            frames_[hand_].referenced = false;
            advance();
        }
        const int evicted = frames_[hand_].page;
        where_.erase(evicted);
        where_[page] = hand_;
        frames_[hand_] = {page, false};
        advance();
        return evicted;
    }

private:
    struct Frame {
        int page;
        bool referenced;
    };
    void advance() { hand_ = hand_ + 1 == capacity_ ? 0 : hand_ + 1; }

    std::size_t capacity_;
    std::size_t hand_ = 0;
    std::vector<Frame> frames_;
    std::unordered_map<int, std::size_t> where_;  // page -> frame
};
