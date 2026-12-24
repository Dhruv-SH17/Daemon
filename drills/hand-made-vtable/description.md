## Task

Write the machinery behind this class hierarchy, without the `virtual` keyword:

```cpp
struct Payoff  { virtual double value(double spot) const = 0; virtual ~Payoff(); };
struct Forward : Payoff { double strike; };    // spot - strike
struct Call    : Payoff { double strike; };    // max(spot - strike, 0)
```

Each class has one table of function pointers, and each object begins with a pointer to its class's table.

```cpp
struct Payoff;

struct PayoffTable {
    double (*value)(const Payoff* self, double spot);
    void (*destroy)(Payoff* self);
};

struct Payoff { const PayoffTable* table; };

Payoff* make_forward(double strike);          // allocated with new
Payoff* make_call(double strike);
double value(const Payoff* p, double spot);   // the "virtual call"
void destroy(Payoff* p);                      // the "virtual destructor"
```

## Requirements

- `value` and `destroy` go through the object's table. They must also work for a new type that the caller defines with its own table.
- All forwards share one table, and all calls share another.
- `destroy(nullptr)` does nothing.
- Don't use `virtual`, `std::function` or `std::variant`.

## Example

```cpp
Payoff* c = make_call(100);
value(c, 110);   // 10
value(c, 90);    // 0
destroy(c);
```
