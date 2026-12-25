#pragma once
#include <cstddef>
#include <functional>

template <class Event>
class Publisher {
public:
    int subscribe(std::function<void(const Event&)> callback) {
        (void)callback;
        return 0;  // TODO
    }
    void unsubscribe(int id) {
        (void)id;  // TODO
    }
    void publish(const Event& event) {
        (void)event;  // TODO
    }
    std::size_t size() const {
        return 0;  // TODO
    }
};
