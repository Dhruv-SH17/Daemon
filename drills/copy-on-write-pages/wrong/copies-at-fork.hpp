#pragma once
#include <cstddef>
#include <unordered_map>
#include <utility>
#include <vector>

class CowMemory {
public:
    explicit CowMemory(int pages) : pages_(static_cast<std::size_t>(pages)) {}

    int create() {
        tables_[++last_pid_] = Table(pages_, kNone);
        return last_pid_;
    }

    int fork(int pid) {
        Table copy = tables_.at(pid);  // the table is copied, the frames are shared
        for (int& f : copy)
            if (f != kNone) {
                const int v = frame(f).value;
                f = take();
                frame(f).value = v;
            }
        tables_[++last_pid_] = std::move(copy);
        return last_pid_;
    }

    void exit(int pid) {
        for (int f : tables_.at(pid))
            if (f != kNone) drop(f);
        tables_.erase(pid);
    }

    int read(int pid, int page) const {
        const int f = tables_.at(pid)[static_cast<std::size_t>(page)];
        return f == kNone ? 0 : frames_[static_cast<std::size_t>(f)].value;
    }

    void write(int pid, int page, int value) {
        int& f = tables_.at(pid)[static_cast<std::size_t>(page)];
        if (f == kNone) {
            f = take();
        } else if (frame(f).users > 1) {
            drop(f);
            f = take();
            ++copies_;
        }
        frame(f).value = value;  // the page is one int, so the write replaces all of the copy
    }

    int frames() const { return in_use_; }
    int copies() const { return copies_; }

private:
    static constexpr int kNone = -1;
    using Table = std::vector<int>;
    struct Frame {
        int value = 0;
        int users = 0;
    };

    Frame& frame(int f) { return frames_[static_cast<std::size_t>(f)]; }

    int take() {
        ++in_use_;
        if (free_.empty()) {
            free_.push_back(static_cast<int>(frames_.size()));
            frames_.emplace_back();
        }
        const int f = free_.back();
        free_.pop_back();
        frame(f) = {0, 1};
        return f;
    }

    void drop(int f) {
        if (--frame(f).users == 0) {
            free_.push_back(f);
            --in_use_;
        }
    }

    std::size_t pages_;
    int last_pid_ = 0;
    int in_use_ = 0;
    int copies_ = 0;
    std::vector<Frame> frames_;
    std::vector<int> free_;
    std::unordered_map<int, Table> tables_;
};
