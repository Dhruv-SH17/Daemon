#pragma once
#include <cstddef>
#include <functional>
#include <map>
#include <utility>

template <class Event>
class Publisher {
public:
    int subscribe(std::function<void(const Event&)> callback) {
        entries_.emplace(next_id_, std::move(callback));
        return next_id_++;
    }
    void unsubscribe(int id) { entries_.erase(id); }
    void publish(const Event& event) {
        const auto copy = entries_;
        for (const auto& [id, callback] : copy) callback(event);
    }
    std::size_t size() const { return entries_.size(); }

private:
    std::map<int, std::function<void(const Event&)>> entries_;
    int next_id_ = 1;
};
