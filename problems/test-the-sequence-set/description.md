## Prerequisites

- Comparing code with a simple model, and random tests: [Test doubles and properties](/learn/test-doubles-and-properties)
- `std::set` or `std::vector<bool>`, to build the model
- Helpful but not needed: how feeds use sequence numbers, in [Market data pipelines](/learn/market-data-pipelines)

## Task

A feed handler remembers which sequence numbers have arrived, so that it can ask for the missing ones. Storing each number would take too much memory, so it stores **ranges**, and merges them as gaps fill. Two versions of this set are correct, and nine have a bug. Write checks that accept the correct ones and catch every broken one.

```cpp
// Set is the version being tested. It has a default constructor, and:
//     void add(std::uint64_t first, std::uint64_t last);        // adds first to last, including both
//     bool contains(std::uint64_t seq);
//     std::uint64_t count();                                    // how many numbers it holds
//     std::size_t ranges();                                     // see below
//     std::uint64_t first_missing(std::uint64_t from);          // the smallest number >= from that it doesn't hold
template <class Set>
void check_sequence_set(auto& expect);
```

## The rules for a correct version

- A new set is empty.
- `add` can overlap numbers that are already there, repeat them, or cover several ranges at once. Numbers are never removed.
- `ranges` is the number of runs of consecutive numbers, each as long as possible. After `add(1, 3)` and `add(4, 6)`, there's **one** range, since 3 and 4 are neighbours. An empty set has none.
- `first_missing(from)` is `from` itself, if the set doesn't hold it.
- Questions don't change any answer.

## How your checks report

- Call `expect(condition, "what you checked")`. If the condition is false, the version is rejected. The text is shown if you reject a correct version.
- `expect` doesn't stop the function, so later checks still run.
- An exception that escapes from your function also rejects the version.

## Constraints

- `first <= last`, and sequence numbers are from 0 to 10^15. Don't test other values.
- One `add` can cover a huge range, and a set can hold 100,000 separate ranges.
- Your checks run with the address sanitizer, and have 5 seconds for each version. Aim for well under one.
- Any random numbers must come from a fixed seed, so that a failure happens again.

## Example

```cpp
Set s;
s.add(1, 3);
s.add(7, 9);
expect(s.first_missing(2) == 4, "4 is the first gap after 2");
expect(s.ranges() == 2, "4 to 6 are still missing");
```

## Why this matters

Some code has rules that are short, and a state that isn't. Merging ranges is one, and so are order books, caches and allocators. You won't think of every combination, so let the computer try thousands, and compare with something too simple to be wrong. "I'd write a brute-force version and compare them on random input" is one of the most useful sentences in a coding interview, and it's how the tests on this site were written.
