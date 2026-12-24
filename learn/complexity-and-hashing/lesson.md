Most coding-screen questions have an obvious slow answer and a fast one. The limits in the question tell you which you need, and a hash map is the tool that most often gets you there.

## Counting the work

**Big-O** describes how work grows with the input size n, ignoring constants. A loop inside a loop is O(n^2). Repeated halving is O(log n). A comparison sort is O(n log n). **Amortised** means averaged over many operations: one `push_back` may copy everything, but n of them cost O(n) in total.

A core does very roughly 10^8 to 10^9 simple operations a second, so the limit on n gives the answer away:

| Largest n | You can afford | Suggests |
|---|---|---|
| 20 | O(2^n) | Subsets, bitmasks |
| 400 | O(n^3) | Floyd-Warshall |
| 5,000 | O(n^2) | A table, every pair |
| 10^5 to 10^6 | O(n log n) or O(n) | Sort, heap, hash map, window |
| 10^12 | O(log n) | Binary search on the answer |

## What a hash map does

It turns a key into a number that picks a bucket. `std::unordered_map` and `std::unordered_set` look up, insert and erase in O(1) **on average**, but O(n) if many keys share a bucket. Each element is a separate allocation, so for a few dozen keys a small array is often quicker. If you need order, or the nearest key, use `std::map` at O(log n).

## Pattern 1: remember what you've seen

For each item, work out which partner it needs, and look that up among the earlier ones.

```cpp
// Is there a pair of prices exactly `gap` apart?
bool has_gap(const std::vector<int>& prices, int gap) {
    std::unordered_set<int> seen;
    for (int p : prices) {
        if (seen.contains(p - gap) || seen.contains(p + gap)) return true;
        seen.insert(p);  // after the lookup, so an item can't match itself
    }
    return false;
}
```

O(n^2) becomes expected O(n), paid for with O(n) memory.

## Pattern 2: a canonical key

To group things that count as equal, turn each into one standard form and use that as the key. For "same symbols in any order", sort them and join them with a separator. Without the separator, {AB, C} and {A, BC} give the same key.

## Pattern 3: prefix sums

Let `prefix[i]` be the sum of the first i items. Items i to j - 1 then sum to `prefix[j] - prefix[i]`.

```cpp
std::vector<long long> prefix_sums(const std::vector<int>& v) {
    std::vector<long long> prefix(v.size() + 1, 0);  // prefix[0] is the empty sum
    for (std::size_t i = 0; i < v.size(); ++i) prefix[i + 1] = prefix[i] + v[i];
    return prefix;
}
```

To count stretches that sum to T, ask at each j how many earlier prefixes equal `prefix[j] - T`, using a map of counts. This works with negative numbers, unlike a sliding window.

## Common mistakes

- **Forgetting the empty prefix.** Start the map with a count of 1 for the sum 0.
- **Testing for a key with `m[key]`.** It inserts. Use `find` or `contains`.
- **32-bit totals.** 200,000 items have about 2 x 10^10 stretches.
- **Hidden loops.** `v.erase(v.begin())` and `s.substr(1)` are O(n), so in a loop they make O(n^2).

## In an interview

State the slow answer and its cost first, then say what it repeats: "For each trade I search all the earlier ones. A hash map makes that search constant time on average." Finish with both costs, time and space, and mention the worst case for hashing before you're asked.
