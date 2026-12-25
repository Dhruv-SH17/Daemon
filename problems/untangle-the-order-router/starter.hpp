#pragma once
#include <functional>
#include <string>
#include <vector>

enum class Venue { lit, dark, auction, internal, reject };

struct Order {
    long qty = 0;
    bool market = false;       // no limit price
    bool hidden = false;       // mustn't be shown
    bool vip = false;
    bool after_hours = false;
};

struct Rule {
    std::string name;
    std::function<bool(const Order&)> when;
    Venue venue;
};

class Router {
public:
    Router(std::vector<Rule> rules, Venue otherwise) {
        (void)rules, (void)otherwise;  // TODO
    }
    Venue route(const Order& order) const {
        (void)order;
        return Venue::lit;  // TODO
    }
    std::string explain(const Order& order) const {
        (void)order;
        return "";  // TODO
    }
    std::vector<std::string> names() const {
        return {};  // TODO
    }
    bool insert_before(const std::string& name, Rule rule) {
        (void)name, (void)rule;
        return false;  // TODO
    }
};

inline Router standard_router() {
    return Router({}, Venue::lit);  // TODO
}
