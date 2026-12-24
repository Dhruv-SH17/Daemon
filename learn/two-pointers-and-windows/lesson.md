There are about n^2 / 2 pairs of items, and as many contiguous stretches. If the data has the right kind of order, two moving positions cover them all in O(n).

**Recognise it by** the words "contiguous", "substring", "longest" or "shortest", or by sorted input and a question about pairs.

## Two pointers

In a **sorted** array, start with the smallest and largest values. If their sum is too small, the smallest can't work with anyone, so drop it. If it's too large, drop the largest.

```cpp
bool has_pair(const std::vector<int>& sorted, long long target) {
    std::size_t lo = 0, hi = sorted.size();  // looking at sorted[lo] and sorted[hi - 1]
    while (lo + 1 < hi) {
        const long long sum = static_cast<long long>(sorted[lo]) + sorted[hi - 1];
        if (sum == target) return true;
        if (sum < target) ++lo;
        else --hi;
    }
    return false;
}
```

Each step rules out one item **for good**, so there are at most n steps. Merging two sorted lists is similar: keep an index in each, and take the better front item.

## The sliding window

Keep a window `[left, right]` and some state about it, such as a sum or a count per symbol. Extend on the right one item at a time, and shrink on the left when needed. Memorise two shapes.

**Longest valid window:** shrink while it's invalid, then measure.

```cpp
// The longest stretch whose sum is at most `limit`. The values aren't negative.
std::size_t longest_within(const std::vector<int>& v, long long limit) {
    std::size_t left = 0, best = 0;
    long long sum = 0;
    for (std::size_t right = 0; right < v.size(); ++right) {
        sum += v[right];
        while (left <= right && sum > limit) sum -= v[left++];
        best = std::max(best, right + 1 - left);
    }
    return best;
}
```

**Shortest valid window:** shrink while it's *still* valid, and measure inside the loop.

```text
for each right:
    add v[right]
    while the window is valid:
        best = min(best, right + 1 - left)
        remove v[left], then ++left
```

Both are O(n), despite the nested loop, because `left` moves at most n times **in total**.

## When it works

Extending the window must only push it one way, towards valid or towards invalid. A sum of non-negative values only grows, and so does the number of different symbols. With **negative values** the sum can fall again, so use prefix sums and a hash map, from [Complexity and hashing](/learn/complexity-and-hashing).

"Exactly k symbols" isn't one-way, but "at most k" is. So count `at_most(k) - at_most(k - 1)`.

A sum can be undone when an item leaves. A maximum can't, and needs a monotonic queue: see [Stacks and monotonic structures](/learn/stacks-and-monotonic-structures).

## Common mistakes

- **`if` instead of `while` when shrinking.** One new item may force several out.
- **Measuring in the wrong place.** After the loop for the longest, inside it for the shortest.
- **Leaving zero counts in the map**, when `counts.size()` is meant to be the number of symbols.
- **Returning the "not found" value.** Start with an impossible length and convert it at the end.

## In an interview

State the property before you write: "The values aren't negative, so the sum only grows as the window extends, and `left` never moves back." That sentence is both your proof and your complexity argument: "Each index enters once and leaves once, so it's O(n)."
