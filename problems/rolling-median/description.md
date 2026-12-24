## Prerequisites

**What you should already know**

- What a heap and a balanced search tree can do, and at what cost
- `std::multiset`: insertion, `find`, and erasing through an iterator

**What to study first**

- In Daemon: the lesson on [heaps and intervals](/learn/heaps-and-intervals)
- In Daemon: problem 18, [Rolling High and Low](/problems/sliding-window-max), which is the easier relative of this one
- The version where nothing is ever removed (LeetCode 295)

## Task

Keep the median of the most recent prices.

```cpp
class RollingMedian {
public:
    explicit RollingMedian(std::size_t window);  // how many prices to keep

    void add(std::int64_t price);
    std::size_t size() const;  // prices in the window now
    double median() const;
};
```

## Requirements

- After more than `window` prices have been added, only the latest `window` count.
- With an odd number of prices, the median is the middle one in sorted order. With an even number, it's the average of the middle two, which can end in .5.
- `median` works before the window is full, using the prices so far. It throws `std::logic_error` if there are none.
- The constructor throws `std::invalid_argument` if `window` is 0.
- `add` is O(log window), and `median` and `size` are O(1).

## Constraints

- Prices are from -10^15 to 10^15, so the average of two is exact in a `double`.
- `window` can be up to 200,000, or larger than the number of prices ever added.

## Example

```cpp
RollingMedian m(3);
m.add(10);
m.median();  // 10
m.add(40);
m.median();  // 25
m.add(20);
m.median();  // 20
m.add(50);   // 10 leaves the window
m.median();  // 40
```

## Why this matters

A rolling median is a standard filter for bad ticks: one wild price moves a mean a long way, but barely moves the median. As an exercise it's a step up from the median of a growing stream, because prices also leave, and a plain heap can't remove from the middle.
