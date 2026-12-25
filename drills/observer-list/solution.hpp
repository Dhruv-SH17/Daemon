#pragma once
#include <algorithm>
#include <cstddef>
#include <deque>
#include <functional>
#include <utility>

template <class Event>
class Publisher {
public:
    int subscribe(std::function<void(const Event&)> callback) {
        entries_.push_back({next_id_, true, std::move(callback)});
        ++live_;
        return next_id_++;
    }

    void unsubscribe(int id) {
        const auto it = std::find_if(entries_.begin(), entries_.end(), [id](const Entry& e) { return e.id == id; });
        if (it == entries_.end() || !it->live) return;
        it->live = false;
        --live_;
        if (!publishing_) entries_.erase(it);  // otherwise its callback may be running
    }

    void publish(const Event& event) {
        publishing_ = true;
        const std::size_t count = entries_.size();  // leaves out any that are added on the way
        for (std::size_t i = 0; i < count; ++i) {
            Entry& e = entries_[i];
            if (e.live) e.callback(event);
        }
        publishing_ = false;
        std::erase_if(entries_, [](const Entry& e) { return !e.live; });
    }

    std::size_t size() const { return live_; }

private:
    struct Entry {
        int id;
        bool live;
        std::function<void(const Event&)> callback;
    };
    std::deque<Entry> entries_;  // push_back doesn't move the entry that's being called
    std::size_t live_ = 0;
    int next_id_ = 1;
    bool publishing_ = false;
};
