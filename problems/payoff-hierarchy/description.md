## Prerequisites

**What you should already know**

- Inheritance, virtual functions and `override`
- `std::unique_ptr` and `std::make_unique`
- What call and put options pay at expiry

**What to study first**

- [Virtual destructors](https://en.cppreference.com/w/cpp/language/destructor#Virtual_destructors)
- [Object slicing](https://en.wikipedia.org/wiki/Object_slicing), and why you can't store derived objects by value in a base type
- [Abstract classes](https://en.cppreference.com/w/cpp/language/abstract_class)
- [The rule of three, five and zero](https://en.cppreference.com/w/cpp/language/rule_of_three)
- Digital options and call spreads, if you haven't met them

## Task

An option's **payoff** is what it pays at expiry, as a function of the price of the underlying asset (the spot). Write a small class hierarchy of payoffs, and a wrapper, `PayoffValue`, that lets you copy and store any of them as easily as an `int`.

```cpp
class Payoff {
public:
    virtual double operator()(double spot) const = 0;
    virtual std::unique_ptr<Payoff> clone() const = 0;
};

class Call    : public Payoff { public: explicit Call(double strike); };
class Put     : public Payoff { public: explicit Put(double strike); };
class Digital : public Payoff { public: Digital(double strike, double payout); };
class Spread  : public Payoff { public: Spread(const Payoff& long_leg, const Payoff& short_leg); };

class PayoffValue {
public:
    PayoffValue(const Payoff& payoff);  // deliberately implicit
    double operator()(double spot) const;
    // plus whatever it needs to be copied, moved and destroyed correctly
};
```

`Payoff` above is incomplete on purpose. Add what a safe polymorphic base class needs.

## Requirements

**The payoffs**

| Class | Pays |
|---|---|
| `Call` | `max(spot - strike, 0)` |
| `Put` | `max(strike - spot, 0)` |
| `Digital` | `payout` if `spot >= strike`, otherwise 0 |
| `Spread` | the long leg's payoff minus the short leg's payoff |

- `clone()` returns a new, independent object of the same concrete type.
- `Spread` keeps its own copies of its legs, so the caller's objects may be destroyed afterwards. A leg can be any payoff, including another `Spread`.

**The base class**

- Deleting any payoff through a `Payoff` pointer is safe.
- Assigning through a `Payoff&` must not compile, as it would copy only the base part (**slicing**). `std::is_copy_assignable_v<Payoff>` must be `false`. The concrete classes must still be copy-constructible.

**`PayoffValue`**

- It owns a private copy of the payoff that it's built from.
- Copying it makes a deep copy: each `PayoffValue` owns exactly one payoff object, shared with nobody.
- Self-assignment is safe.
- If `clone()` throws during copy assignment, the exception propagates and the target keeps its old payoff.
- Moving is `noexcept` and never calls `clone()`. A moved-from object will only be destroyed or assigned to.

## Constraints

- The tests define their own classes derived from `Payoff`, overriding `operator()` and `clone()`. Your code must work with those too, so it can't use a fixed list of types.
- `clone()` never returns null.

## Example

```cpp
PayoffValue call = Call(100);
call(120);             // 20
call(90);              // 0

PayoffValue bull = Spread(Call(100), Call(110));
bull(105);             // 5
bull(150);             // 10

PayoffValue copy = bull;
bull = Digital(100, 1);
bull(150);             // 1
copy(150);             // 10: unaffected
```

## Why this matters

Pricing libraries at banks are full of hierarchies like this one: payoffs, models, curves. The pricer sees only the base class, so new products can be added without changing it.

The exercise tests basic C++ ownership. Interviewers often follow up on what goes wrong without a virtual destructor, what slicing is, and how to copy an object when you only have a base reference.
