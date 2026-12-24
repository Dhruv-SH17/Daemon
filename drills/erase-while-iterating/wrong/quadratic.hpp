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
    for (auto it = orders.begin(); it != orders.end();)
        it = it->client == client ? orders.erase(it) : it + 1;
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
