#pragma once
#include <algorithm>
#include <cstddef>
#include <map>
#include <vector>

struct Order {
    int id;
    int client;
};

inline std::size_t cancel_client(std::vector<Order>& orders, int client) {
    // Moves the survivors to the front, then cuts off the rest.
    const auto new_end = std::remove_if(orders.begin(), orders.end(),
                                        [=](const Order& o) { return o.client == client; });
    const auto removed = static_cast<std::size_t>(orders.end() - new_end);
    orders.erase(new_end, orders.end());
    return removed;
}

inline std::size_t cancel_client(std::map<int, Order>& orders, int client) {
    std::size_t removed = 0;
    for (auto it = orders.begin(); it != orders.end();) {
        if (it->second.client == client) {
            orders.erase(it);
            ++it;
            ++removed;
        } else {
            ++it;
        }
    }
    return removed;
}
