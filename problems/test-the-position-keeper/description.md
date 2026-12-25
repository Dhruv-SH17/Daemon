## Prerequisites

- Choosing test cases by groups and edges: [Unit testing](/learn/unit-testing)
- What a long and a short position are: [Markets and orders](/learn/markets-and-orders)

## Task

A position keeper tracks what a strategy holds, what it paid on average, and the profit it has locked in. Twelve versions are waiting. Two are correct, and ten have one bug each. Write checks that accept the correct ones and catch every broken one.

```cpp
// Keeper is the version being tested. It has a default constructor, and:
//     void fill(std::int64_t qty, std::int64_t price);  // qty > 0 is a buy, qty < 0 a sell
//     std::int64_t position() const;                    // > 0 is long, < 0 is short
//     double average_price() const;
//     double realised() const;                          // profit locked in so far
template <class Keeper>
void check_position_keeper(auto& expect);
```

## The rules for a correct version

A new keeper has position 0, average price 0 and realised profit 0. For each fill:

- **Opening or adding:** if the position is 0, or on the same side as the fill, the average price becomes the average of all the units held, weighted by quantity. Nothing is realised.
- **Reducing:** if the fill is on the other side, it closes as many units as it can. Closing a long unit adds `price - average_price` to the realised profit, and closing a short unit adds `average_price - price`. The average price of the units that are left doesn't change.
- **Going through zero:** if the fill is larger than the position, it closes all of it. The units left over open a new position at the fill's price.
- **Flat:** whenever the position is 0, the average price is 0. The realised profit is kept.
- A fill with a quantity of 0 changes nothing.

Prices can be zero or negative, as they are for spreads and for some energy contracts.

## How your checks report

- Call `expect(condition, "what you checked")`. If the condition is false, the version is rejected. The text is shown if you reject a correct version.
- `expect` doesn't stop the function, so later checks still run.
- An exception that escapes from your function also rejects the version.

## Constraints

- Keep quantities between -1,000 and 1,000, prices between -10,000 and 10,000, and use at most 500 fills for each keeper.
- Inside those limits, a correct version is within 0.001 of the exact answer for `average_price` and `realised`. Allow for that: comparing doubles with `==` may reject a correct version.
- `position` is exact.
- Your checks must finish within a second or so for each version.

## Example

```cpp
Keeper k;
k.fill(100, 50);
k.fill(-40, 53);
expect(k.position() == 60, "part of a long is sold");
expect(std::abs(k.realised() - 120) < 0.01, "40 units made 3 each");
```

## Why this matters

Writing the code is half the job. The other half is convincing yourself, and a reviewer, that it's right. Interviewers often ask "how would you test this?", and a list of examples is a weak answer. A strong one names the cases, says why each is different, and knows which bug it would catch. Profit and loss is a good subject, because a sign error here looks plausible for days.
