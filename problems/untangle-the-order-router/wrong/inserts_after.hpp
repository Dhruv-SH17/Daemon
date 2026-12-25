#pragma once
#include <algorithm>
#include <functional>
#include <string>
#include <utility>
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
    Router(std::vector<Rule> rules, Venue otherwise) : rules_(std::move(rules)), otherwise_(otherwise) {}

    Venue route(const Order& order) const {
        const Rule* rule = match(order);
        return rule ? rule->venue : otherwise_;
    }
    std::string explain(const Order& order) const {
        const Rule* rule = match(order);
        return rule ? rule->name : "otherwise";
    }
    std::vector<std::string> names() const {
        std::vector<std::string> all;
        for (const Rule& r : rules_) all.push_back(r.name);
        return all;
    }
    bool insert_before(const std::string& name, Rule rule) {
        const auto it = std::find_if(rules_.begin(), rules_.end(), [&](const Rule& r) { return r.name == name; });
        if (it == rules_.end()) return false;
        rules_.insert(it + 1, std::move(rule));
        return true;
    }

private:
    const Rule* match(const Order& order) const {
        const auto it = std::find_if(rules_.begin(), rules_.end(), [&](const Rule& r) { return r.when(order); });
        return it == rules_.end() ? nullptr : &*it;
    }

    std::vector<Rule> rules_;
    Venue otherwise_;
};

inline Router standard_router() {
    using O = const Order&;
    return Router({
        {"no quantity", [](O o) { return o.qty <= 0; }, Venue::reject},

        {"after hours: VIP, too small", [](O o) { return o.after_hours && o.vip && o.qty < 100; }, Venue::reject},
        {"after hours: VIP", [](O o) { return o.after_hours && o.vip; }, Venue::internal},
        {"after hours: market order", [](O o) { return o.after_hours && o.market; }, Venue::reject},
        {"after hours", [](O o) { return o.after_hours; }, Venue::auction},

        // Everything below is during the day.
        {"block: market order", [](O o) { return o.qty >= 10'000 && o.market && !o.vip; }, Venue::lit},
        {"block", [](O o) { return o.qty >= 10'000; }, Venue::dark},
        {"VIP: hidden", [](O o) { return o.vip && o.hidden; }, Venue::dark},
        {"VIP", [](O o) { return o.vip; }, Venue::internal},
        {"hidden", [](O o) { return o.hidden && o.qty >= 500; }, Venue::dark},
    }, Venue::lit);
}
