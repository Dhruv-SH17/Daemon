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
    const std::size_t before = orders.size();
    for (std::size_t i = 0; i < orders.size(); ++i)
        if (orders[i].client == client) orders.erase(orders.begin() + static_cast<std::ptrdiff_t>(i));
    return before - orders.size();
}

inline std::size_t cancel_client(std::map<int, Order>& orders, int client) {
    std::size_t removed = 0;
    for (auto it = orders.begin(); it != orders.end();) {
        if (it->second.client == client) {
            it = orders.erase(it);
            ++removed;
        } else {
            ++it;
        }
    }
    return removed;
}
