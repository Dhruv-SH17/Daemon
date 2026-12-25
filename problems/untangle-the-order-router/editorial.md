## Approach

Work in steps that can each be checked:

1. **Pin the old behaviour.** The function has four flags and compares the quantity with 0, 100, 500 and 10,000. Every combination of the flags, with quantities around those numbers, is a few hundred calls at most. Compare old and new on all of them, and run that after every step.
2. **Build the engine.** `route` and `explain` both need "the first rule that matches", so one private function finds it. If each had its own loop, they could drift apart.
3. **Move one branch at a time.** The after-hours branch is separate, so do it first.
4. **Delete the old function** in its own commit.

## Turning nesting into order

The old code sets a value and then changes its mind:

```cpp
v = Venue::dark;
if (o.market && !o.vip) v = Venue::lit;
```

In a list where the first match wins, the exception goes **above** the general case. After that, each rule can assume that the ones above it failed. That's why "after hours" needs only one condition, and why nothing below it mentions the time.

The cost is that order now carries meaning. Swapping two rules changes behaviour without any error. The tests guard against it in two ways: they compare every order with the old code, and they check that each rule decides something. A general rule placed too high makes the one below it dead, and the second check finds that.

## The oddities

A large market order from an ordinary client goes to the lit market even if it's `hidden`, and a hidden order under 500 is shown. Both may be mistakes. Neither is yours to fix in this change. Give the rule a clear name, ask the owner, and change it in a separate commit whose only purpose is that.

## Complexity

`route` checks up to 10 rules through `std::function`, so tens of nanoseconds. That's fine for routing client orders. On a hot path, the same table could be a `constexpr` array of function pointers, or flags packed into bits that index a lookup table.

## When not to do this

With three or four cases, early returns are clearer than an engine:

```cpp
if (o.qty <= 0) return Venue::reject;
if (o.after_hours) return route_after_hours(o);
```

The table is worth it here because something needs the rules as **data**: compliance wants their names, and desks want to insert their own.

## Follow-up questions

- **How would you roll this out?** Run both in production, act on the old answer, and log any difference. Switch once it's been quiet for long enough.
- **The rules should come from a config file. What changes?** `when` can't be a lambda any more. You'd need conditions as data, such as a field, an operator and a value, plus checks when the file is loaded. That's a small language, so be sure that you need it.
- **How would you review this change?** Ask for the comparison test first, in its own commit. Then the refactor can be checked by running it, rather than by reading every branch.
