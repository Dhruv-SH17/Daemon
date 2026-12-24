A heap answers one question quickly: what's the smallest (or largest) item right now? Interval questions are mostly about sorting, and often use a heap as well.

**Recognise a heap by** "k largest", "k closest", "merge k", "next to finish" or "median of a stream". **Recognise intervals by** start and end times.

## Heaps

A **heap** is a tree stored in an array, where each parent is at least as good as its children. Reading the top is O(1), push and pop are O(log n), and building one from n items is O(n). It isn't sorted, and you can't search it.

`std::priority_queue` puts the **largest** on top. For the smallest, reverse the comparison:

```cpp
using MinHeap = std::priority_queue<int, std::vector<int>, std::greater<>>;
```

**The k largest of a stream:** keep a **min**-heap of size k. The top is the weakest of your k, which is the one a new item must beat. That's O(n log k) time and O(k) memory.

**Merging k sorted lists:** keep the front item of each list in a min-heap. Pop the smallest, and push the next one from the same list. That's O(N log k) for N items.

**The median of a growing stream:** split the values into two halves.

```cpp
class StreamMedian {
public:
    void add(int x) {
        low_.push(x);
        high_.push(low_.top());  // pass the largest of the lower half across
        low_.pop();
        if (high_.size() > low_.size()) low_.push(high_.top()), high_.pop();
    }
    double median() const {  // needs at least one value
        return low_.size() > high_.size() ? low_.top() : (static_cast<double>(low_.top()) + high_.top()) / 2;
    }

private:
    std::priority_queue<int> low_;                                       // largest on top
    std::priority_queue<int, std::vector<int>, std::greater<>> high_;  // smallest on top
};
```

A heap can't remove from the middle. Either use **lazy deletion** (leave the old entry, and skip it when it reaches the top), or use a `std::multiset`, as in [Rolling Median Price](/problems/rolling-median).

## Intervals

First ask whether the ends are included. For **half-open** intervals, `[start, end)`, one that ends at 5 doesn't overlap one that starts at 5. Two of them overlap when `a.start < b.end && b.start < a.end`.

**Merging:** sort by start. Each interval can then only overlap the last merged one. Extend it with `max(last.end, end)`, or add a new one.

**How many at once?** Turn each interval into two events, +1 at the start and -1 at the end. Sort them and keep a running total. This is a **sweep line**.

```cpp
int most_open(const std::vector<std::pair<int, int>>& intervals) {
    std::vector<std::pair<int, int>> events;
    for (auto [start, end] : intervals) {
        events.emplace_back(start, +1);
        events.emplace_back(end, -1);  // at equal times, -1 sorts first, as half-open needs
    }
    std::sort(events.begin(), events.end());
    int open = 0, most = 0;
    for (auto [time, change] : events) most = std::max(most, open += change);
    return most;
}
```

**The most intervals that don't overlap:** sort by **end**, and take each one that fits. Finishing early never leaves you fewer choices. If the intervals have different profits, this fails, and you need dynamic programming.

## Common mistakes

- **A max-heap for the k largest.** You need the smallest of them at hand, so it's a min-heap.
- **Setting the merged end to `end`** instead of the maximum. An interval inside another then shortens it.
- **Handling starts before ends at the same time** with half-open intervals.
- **Sorting by start to choose the most intervals.** One long early interval ruins it.

## In an interview

Name the invariant: "The heap holds the k largest so far, with the smallest on top, so each new item needs one comparison and at most O(log k) work." For intervals, ask about touching ends before writing anything, since it decides between `<` and `<=`.
