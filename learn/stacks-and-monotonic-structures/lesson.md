A stack gives you the most recent item first, which suits nesting, undo and parsing. Kept in sorted order, it also answers "what's the next larger item?" for a whole array in one pass.

**Recognise it by** "the last opened closes first", or by "next greater", "previous smaller", "how long until" and "largest rectangle".

## The plain stack

Use a `std::vector` with `push_back`, `back` and `pop_back`. Calling `back` or `pop_back` on an empty one is undefined behaviour, so check first.

You can store a **summary** beside each item, such as the lowest value so far. When the item is popped, its summary goes with it, so undo is free.

## The monotonic stack

Keep the items that are **still waiting** for an answer. A new item answers every waiting one that's smaller. Pop those, then push the new one.

```cpp
// For each item, the index of the next strictly greater one, or -1.
std::vector<int> next_greater(const std::vector<int>& v) {
    std::vector<int> answer(v.size(), -1);
    std::vector<int> waiting;  // indices, whose values never increase from bottom to top
    for (int i = 0; i < static_cast<int>(v.size()); ++i) {
        while (!waiting.empty() && v[waiting.back()] < v[i]) {
            answer[waiting.back()] = i;
            waiting.pop_back();
        }
        waiting.push_back(i);
    }
    return answer;
}
```

```text
5 3 4 6
push 5            waiting: 5
push 3            waiting: 5 3
4 answers 3       waiting: 5 4
6 answers 4, 5    waiting: 6
```

Each index is pushed once and popped at most once, so it's O(n). For the next **smaller** item, turn the comparison round.

When a stack of increasing values pops an item, the new item is the first smaller one on its right, and the one now below is the nearest smaller on its left. Knowing both sides solves the largest rectangle under a chart. (With equal values, one side can stop early at an equal bar, but another of the equal bars still gets the full width.)

## The monotonic queue

A sliding window's maximum is the same idea, but old items also leave from the front.

```cpp
// The maximum of each stretch of k items.
std::vector<int> window_max(const std::vector<int>& v, std::size_t k) {
    std::vector<int> out;
    std::deque<std::size_t> best;  // indices, with strictly decreasing values
    for (std::size_t i = 0; i < v.size(); ++i) {
        while (!best.empty() && v[best.back()] <= v[i]) best.pop_back();  // older and no larger
        best.push_back(i);
        if (best.front() + k <= i) best.pop_front();  // has left the window
        if (i + 1 >= k) out.push_back(v[best.front()]);
    }
    return out;
}
```

## Evaluating expressions

In **postfix** order, operators follow their operands: `2 3 4 * +` means 2 + 3 * 4. Push numbers. For an operator, pop two, apply it, and push the result. The first one popped is the **right** operand.

For normal notation, write one function per level of precedence. A sum is products joined by `+` and `-`. A product is values joined by `*` and `/`. A value is a number, or a sum in brackets. This is a **recursive descent parser**, and [Compile a Trading Formula](/problems/formula-evaluator) builds one.

## Common mistakes

- **Storing values instead of indices.** You nearly always need the position too.
- **`<` or `<=`.** Decide what equal items do, and test `{7, 7}`.
- **Forgetting the items left on the stack at the end.** For rectangles, add a final value that's lower than everything.
- **Popping an empty stack.** Put the `empty()` check first.

## In an interview

Say what the stack holds: "It holds the items still waiting for an answer, and their values never increase." Then the cost: "There's a loop in a loop, but each item is pushed and popped at most once, so it's O(n) in total."
