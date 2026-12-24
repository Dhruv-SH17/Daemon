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
    (void)orders, (void)client;  // TODO
    return 0;
}

inline std::size_t cancel_client(std::map<int, Order>& orders, int client) {
    (void)orders, (void)client;  // TODO
    return 0;
}
