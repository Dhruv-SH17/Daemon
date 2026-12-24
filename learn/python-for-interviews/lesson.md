Python is a good choice for an algorithm round: there's less to type and the containers are built in. You need to know them well enough to write without looking anything up, and know what each call costs.

Read [Python essentials](/learn/python-essentials) first. To practise the algorithms, solve [LeetCode](https://leetcode.com/problemset/) problems in Python with a timer running. The problems linked to this lesson practise the small data tasks near the end. They use pandas, so read [pandas for market data](/learn/pandas-for-market-data) before you try them.

## Counting and grouping

```python
from collections import Counter, defaultdict

c = Counter("abracadabra")
c.most_common(2)          # [('a', 5), ('b', 2)]
c["z"]                    # 0, and "z" isn't added

groups = defaultdict(list)
for word in ["eat", "tea", "tan"]:
    groups["".join(sorted(word))].append(word)
```

Reading a missing key from a `defaultdict` **adds** it. Use `if key in groups` to test without that side effect.

## Queues, stacks and heaps

- **Stack:** a list, with `append` and `pop`.
- **Queue:** `collections.deque`, with `append` and `popleft`. Never use `lst.pop(0)`, which is O(n).
- **Priority queue:** `heapq`, a set of functions that work on an ordinary list.

```python
import heapq
h = []
heapq.heappush(h, (price, order_id))
price, order_id = heapq.heappop(h)     # the smallest
```

`heapq` is a **min-heap**. For the largest first, push `-price`. Tuples compare item by item, so when two prices are equal the next field decides. If that field can't be compared, Python raises a `TypeError`. Put a counter in second place to avoid it, which also keeps equal items in arrival order.

To keep the `k` largest of a stream, hold a min-heap of size `k`, and replace the smallest when a larger item comes. That's O(n log k).

## Searching and sorting

```python
from bisect import bisect_left, bisect_right
a = [10, 20, 20, 30]
bisect_left(a, 20)    # 1: the first position with a[i] >= 20
bisect_right(a, 20)   # 3: the first position with a[i] > 20
```

These are `lower_bound` and `upper_bound` from C++. Finding the position is O(log n), but inserting into the list there is O(n).

Sort with a key:

```python
people.sort(key=lambda p: (-p.score, p.name))   # high score first, then name
```

`sorted(x)` returns a new list. `x.sort()` sorts in place and returns `None`, so `x = x.sort()` loses your data.

## Memoisation

```python
from functools import lru_cache

@lru_cache(maxsize=None)
def ways(n):
    return 1 if n < 2 else ways(n - 1) + ways(n - 2)
```

One line turns an exponential recursion into a linear one. The arguments must be hashable, so pass indices rather than lists. The default recursion limit is about 1,000 calls. For anything deeper, write a loop or build a table from the bottom up.

## Templates to know by heart

**Sliding window:** the longest part of a string without a repeated character.

```python
def longest_unique(s):
    last = {}
    start = best = 0
    for i, ch in enumerate(s):
        if ch in last and last[ch] >= start:
            start = last[ch] + 1
        last[ch] = i
        best = max(best, i - start + 1)
    return best
```

**Breadth-first search** on a grid of `.` and `#`:

```python
from collections import deque

def shortest(grid, start, goal):
    rows, cols = len(grid), len(grid[0])
    queue = deque([(start, 0)])
    seen = {start}
    while queue:
        (r, c), dist = queue.popleft()
        if (r, c) == goal:
            return dist
        for nr, nc in ((r+1, c), (r-1, c), (r, c+1), (r, c-1)):
            if 0 <= nr < rows and 0 <= nc < cols and grid[nr][nc] == "." and (nr, nc) not in seen:
                seen.add((nr, nc))
                queue.append(((nr, nc), dist + 1))
    return -1
```

Mark a cell as seen when you **add** it, not when you take it out. Otherwise the same cell can be queued many times.

**LRU cache:** `OrderedDict` has `move_to_end(key)` and `popitem(last=False)`. Offer it, but be ready to build the [linked list version](/problems/lru-cache), because that's usually the point of the question.

## Practical rounds

Quant developer interviews often use a small data task instead of a puzzle: read lines, group, and report. Aim for clear steps.

```python
def vwap(lines):
    totals = defaultdict(lambda: [0.0, 0])
    for line in lines:
        symbol, price, qty = line.split(",")
        t = totals[symbol]
        t[0] += float(price) * int(qty)
        t[1] += int(qty)
    return {s: value / qty for s, (value, qty) in totals.items()}
```

Then talk about what could go wrong: a blank line, a header, a quantity of 0, a file that's too big for memory. Asking which of these matter is part of the task.

## Small habits that save time

- `for i, x in enumerate(xs)` and `for a, b in zip(xs, ys)`. `zip` stops at the shorter one.
- `float("inf")` as a starting minimum, or `min(xs, default=0)` for an input that may be empty.
- `divmod(a, b)` for the quotient and the remainder.
- Type hints on the function you were asked for: `def two_sum(xs: list[int], target: int) -> tuple[int, int] | None`.
- A few `assert` lines at the bottom as tests. They take seconds and show good habits.

## Common mistakes

- **Appending a list that you go on changing.** In backtracking, save `cur[:]`, not `cur`.
- **Hidden O(n) steps** in a loop: `in` on a list, slicing, `pop(0)`, `min(xs)`.
- **Using a name such as `list`, `max` or `sum` for a variable.** The built-in is then gone.
- **Clever one-liners.** You have to explain and debug them. Clear code scores better.

## In an interview

Say what your containers cost as you use them: "This is a set, so the lookup is O(1) and the whole pass is O(n)." If you're asked for C++ later, know what you leaned on: `dict` is a hash table, `heapq` is `std::push_heap`, and `sorted` is stable, like `std::stable_sort`. If the role is mainly C++, ask whether they'd prefer you to use it.
