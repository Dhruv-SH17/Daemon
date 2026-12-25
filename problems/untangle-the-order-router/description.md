## Prerequisites

- Pinning down behaviour before changing it: [Refactoring legacy code](/learn/refactoring-legacy-code)
- `std::function` and lambdas
- Optional warm-up: the drill [Pin Down the Legacy Fee](/drills/pin-down-the-legacy-fee)

## Task

This function decides where an order goes. It's grown for years, each change has added a branch, and compliance now wants to know **why** each order went where it did.

```cpp
enum class Venue { lit, dark, auction, internal, reject };

struct Order {
    long qty = 0;
    bool market = false;       // no limit price
    bool hidden = false;       // mustn't be shown
    bool vip = false;
    bool after_hours = false;
};

Venue legacy_route(const Order& o) {
    Venue v = Venue::lit;
    if (o.qty > 0) {
        if (o.after_hours) {
            if (o.vip) {
                v = Venue::internal;
                if (o.qty < 100) v = Venue::reject;
            } else {
                v = Venue::auction;
            }
            if (o.market && v == Venue::auction) v = Venue::reject;
        } else {
            if (o.qty >= 10000) {
                v = Venue::dark;
                if (o.market && !o.vip) v = Venue::lit;
            } else if (o.vip) {
                v = Venue::internal;
                if (o.hidden) v = Venue::dark;
            } else if (o.hidden) {
                if (o.qty >= 500) v = Venue::dark;
            }
        }
    } else {
        v = Venue::reject;
    }
    return v;
}
```

Replace it with a list of named rules, where **the first rule that matches decides**:

```cpp
struct Rule {
    std::string name;
    std::function<bool(const Order&)> when;
    Venue venue;
};

class Router {
public:
    Router(std::vector<Rule> rules, Venue otherwise);
    Venue route(const Order& order) const;
    std::string explain(const Order& order) const;
    std::vector<std::string> names() const;
    bool insert_before(const std::string& name, Rule rule);
};

Router standard_router();
```

## Requirements

- `route` returns the venue of the first rule whose `when` is true, or `otherwise` if none is.
- `explain` returns the name of that rule, or `"otherwise"`.
- `names` returns the names of the rules, in order.
- `insert_before` puts a new rule just before the one called `name`, and returns `true`. If no rule has that name, it changes nothing and returns `false`. If several do, it uses the first.
- `standard_router` returns a router that gives the same venue as `legacy_route` for **every** order. Where the old code looks odd, keep the oddity.
- In `standard_router`, every rule must have a name of its own, which isn't empty or `"otherwise"`, and must decide at least one order. A rule that never decides is dead code.
- It must have at least 6 rules. One rule for each venue, with all the old conditions inside it, would explain nothing.

## Constraints

- Any `long` is a possible quantity.
- Your code can't mention `legacy_route`. Keep a copy elsewhere if you want to compare.
- `when` functions have no side effects.

## Example

```cpp
Router r({{"empty", [](const Order& o) { return o.qty <= 0; }, Venue::reject}}, Venue::lit);
r.route({.qty = 100});    // Venue::lit
r.explain({.qty = 100});  // "otherwise"
r.explain({.qty = 0});    // "empty"
```

## Why this matters

Practical interviews often start from code that works and is hard to change, then ask for a feature. What's judged is how you keep it working while you move it. The routing table is also a design worth knowing: rules become data that can be listed, logged, tested one at a time, and reordered without touching the engine.
