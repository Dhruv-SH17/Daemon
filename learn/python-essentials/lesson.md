Trading firms use Python for research, tooling and tests, even when the trading system is in C++. Many interviews let you choose it. The syntax is easy. What catches C++ programmers is the model underneath.

Work through the checks by predicting each answer **before** you run the code yourself. The drill uses NumPy, which has [its own lesson](/learn/numpy-for-market-data) later.

## Names, not boxes

In C++, a variable is a piece of memory. In Python, it's a **name attached to an object**. Assignment never copies. It attaches a name.

```python
a = [1, 2, 3]
b = a            # a second name for the same list
b.append(4)
print(a)         # [1, 2, 3, 4]
```

Objects are either **mutable** (list, dict, set, most classes) or **immutable** (int, float, str, tuple). You can't change an immutable object, so sharing one is always safe.

Function arguments work the same way: the parameter becomes another name for the caller's object. A function can change a list that you pass in, but assigning to the parameter only moves its own name.

Use `==` to compare values. Use `is` to ask whether two names mean the same object, and in practice only for `x is None`.

## Three famous traps

**Default arguments are created once**, when `def` runs:

```python
def add(x, seen=[]):
    seen.append(x)
    return seen
add(1); add(2)
print(add(3))    # [1, 2, 3]
```

Write `seen=None`, and create the list inside the function.

**Multiplying a list copies references:**

```python
rows = [[0] * 3] * 2
rows[0][0] = 7
print(rows)      # [[7, 0, 0], [7, 0, 0]]
```

Both rows are the same list. Use `[[0] * 3 for _ in range(2)]`.

**Closures look up names when they're called**, not when they're made:

```python
fs = [lambda: i for i in range(3)]
print([f() for f in fs])     # [2, 2, 2]
```

Write `lambda i=i: i` to capture the current value.

## Numbers

Integers never overflow. They grow as needed, which is convenient and slow. A small int takes 28 bytes in CPython on a 64-bit machine.

`/` always gives a float. `//` rounds **down**, not towards zero as in C++. So `-7 // 2` is -4, and `-7 % 2` is 1. `round` rounds halves to the nearest even number: `round(2.5)` is 2.

Floats are C++ doubles, with the same problems: `0.1 + 0.2 == 0.3` is `False`. Use integer ticks or `decimal` for prices.

## What things cost

| Operation | Cost |
|---|---|
| `lst[i]`, `lst.append(x)`, `lst.pop()` | O(1), amortised for append |
| `lst.pop(0)`, `lst.insert(0, x)` | O(n) |
| `x in lst` | O(n) |
| `x in some_set`, `d[key]` | O(1) on average |
| `lst[a:b]` | O(b - a): it copies |
| `sorted(lst)` | O(n log n), and stable |

On a laptop, looking for the last item in a list of 100,000 takes roughly 0.5 ms. In a set, it takes about 50 ns.

A `dict` keeps the order in which keys were added. Keys must be hashable, which in practice means immutable: a tuple works and a list doesn't.

## Generators and context managers

A **generator** produces values one at a time, so it can go through a file larger than memory:

```python
def big_trades(lines):
    for line in lines:
        symbol, price, qty = line.split(",")
        if int(qty) > 10_000:
            yield symbol, float(price)
```

It can only be used once. A second loop over it finds nothing.

A **context manager** is Python's RAII. `with open(path) as f:` closes the file however the block ends. Don't rely on `__del__` for clean-up.

## NumPy

A Python list holds pointers to separate objects. A NumPy array is one block of raw numbers, as in C++, and its operations are compiled loops.

```python
total = 0.0
for v in values:          # slow: every step creates and checks objects
    total += v * 2

total = (values * 2).sum()   # tens of times faster for a large array
```

Replacing the loop with whole-array operations is called **vectorising**. Three things differ from lists:

- **Slices are views.** Changing `a[1:4]` changes `a`. Use `.copy()` if you don't want that.
- **Integers have a fixed size**, and wrap round silently when arrays overflow.
- **Filter with a mask:** `prices[qty > 100]`. That gives a copy.

pandas builds tables on top. `df.groupby("symbol")["qty"].sum()` adds up by group, and `pd.merge_asof(trades, quotes, on="time")` finds the latest quote for each trade. Both inputs to `merge_asof` must be sorted by time, and their time columns must have the same unit. [pandas for market data](/learn/pandas-for-market-data) goes further.

## The GIL

In the standard build of CPython, a thread must hold the **global interpreter lock** to run Python code. Four threads doing pure Python arithmetic take about as long as doing the same work one after another.

- **Waiting for the network or disk?** Threads or `asyncio` are fine, because the lock is released while waiting.
- **Heavy computing?** Use `multiprocessing`, or code that releases the lock, as many NumPy operations do.

Since Python 3.14 there's an officially supported build without the lock. It's a separate, optional build, and not the default.

The GIL doesn't make your code thread-safe. `counter += 1` is several steps, and another thread can run between them.

## Calling fast code

When Python is too slow, move the inner loop, not the whole program. Try NumPy first, then a C++ function through `pybind11`. Pass whole arrays across the boundary: crossing it once for each element throws away the gain.

## Common mistakes

- **Removing items from a list while looping over it.** Items get skipped. Build a new list instead.
- **`except:` with nothing after it.** It hides typos, and even Ctrl+C. Name the exception.
- **Looping over DataFrame rows.** Use column operations.
- **Building a string with `+=` in a loop.** Collect the parts and use `"".join(parts)`.

## In an interview

Expect "what does this print?" and "how would you make this faster?". For the first, talk about names and objects. For the second, give the order you'd try things: "a better algorithm or container, then NumPy, then C++ for the inner loop, and I'd profile with `cProfile` before any of them."
