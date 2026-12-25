C++20 ranges let you pass a container to an algorithm, and join small steps into a pipeline. The code gets shorter, and a whole class of mismatched `begin` and `end` bugs goes away. They also bring a new way to refer to memory that has gone, which is what interviewers like to ask about.

## Algorithms on whole ranges

A **range** is anything with a `begin` and an `end`. The versions of the algorithms in `std::ranges` take one directly:

```cpp
struct Trade { std::string symbol; long price; int size; };

std::ranges::sort(trades, std::greater{}, &Trade::price);   // highest price first
```

The last argument is a **projection**: what to look at in each item before comparing. It replaces most of the small lambdas that people write for sorting.

The end can have a different type from the beginning. It's then called a **sentinel**, and only has to answer "have we finished?".

## Views

A **view** is a range that's cheap to move and usually owns nothing. It describes work to do on another range:

```cpp
auto notionals = trades
    | std::views::filter([](const Trade& t) { return t.size >= 100; })
    | std::views::transform([](const Trade& t) { return t.price * t.size; });

for (long n : notionals) total += n;
```

Building `notionals` does no work. Each step of the loop asks `transform` for an item, which asks `filter`, which looks for the next match in `trades`. Nothing is stored in between. This is **lazy evaluation**, and it has two useful results:

- **It can stop early.** With `| std::views::take(2)` on the end, the loop ends after two matches. It does look for a third first, because the loop steps forward before it checks the count. So items up to the third match are examined, and the rest aren't.
- **It can be endless.** `std::views::iota(0)` counts up until something stops it.

It also has a cost. The work is done **again** each time you loop.

| View | Gives |
|---|---|
| `filter`, `transform`, `take`, `drop` | What the names say |
| `keys`, `values` | One half of each pair in a map |
| `split` | The parts between separators |
| `zip`, `enumerate` (C++23) | Items from two ranges together, or with an index |
| `chunk`, `slide`, `chunk_by` (C++23) | Groups, rolling windows, runs |

To store the result, C++23 has `std::ranges::to<std::vector>()`. In C++20, copy it with a loop.

## The order of steps matters

`filter` has to read an item to test it, and then it's read again to be used. So with `transform` **before** `filter`, the function runs twice for each item that passes. For the numbers 1 to 6, keeping three of them, we counted 9 calls instead of 6. Filter first when you can, and keep slow functions out of the middle of a pipeline.

## Who owns the data?

This is the part to know well. A pipeline stores its source in one of two ways:

| You pipe | It stores | So |
|---|---|---|
| A named container | A `ref_view`: a pointer | The container must outlive the view |
| A temporary, or `std::move(v)` | An `owning_view`: the container itself | The view carries its data, and can only be moved |

The lambdas are stored in the view too, along with whatever they captured. So this is broken:

```cpp
auto large(const std::vector<Trade>& trades, int limit) {
    return trades | std::views::filter([&](const Trade& t) { return t.size >= limit; });
}
```

The reference to `trades` may be fine, because the caller owns it. But `limit` is a parameter, and it's gone when the function returns. The lambda runs later, in the caller's loop, and reads dead stack memory. Capture `[limit]` instead.

A small test often passes anyway, because nothing has overwritten the stack yet. AddressSanitizer reports it: see [debuggers and sanitizers](/learn/debuggers-and-sanitizers).

Changing the container is the other danger. A view over a vector holds iterators while you loop, so a `push_back` in the loop can invalidate them, as in [inside the standard containers](/learn/stl-internals).

## Two surprises in `filter`

**It remembers its first match.** The first call to `begin` on a `filter` view searches for a match and saves it, so that the next call is quick. If you then change that item so that it no longer matches, `begin` still returns it.

**It can't be read when it's `const`**, for the same reason: `begin` has to save something. A function that takes a view as `const auto&` won't compile with one. Take `auto&&`, or take the view by value.

## Is it fast?

With optimisation, usually as fast as the loop. On a Zen 5 laptop with g++ 15 at `-O2`, filtering and summing a million integers took about 0.6 ns an item with views, and 1.0 ns with a hand-written loop. The compiler chose different instructions, and it could as easily have gone the other way. So measure the code that matters.

Without optimisation, the same pipeline took about 70 ns an item, against 2 for the loop. Every step is a real function call. That matters if you run debug builds against live data.

## Writing your own

Derive from `std::ranges::view_interface`, and give the class a `begin` and an `end`. Your iterator needs `value_type`, `difference_type`, `*`, `++` and a comparison with the end. To read the range more than once, it also needs a default constructor, and `==` with itself. Check it with `static_assert(std::ranges::forward_range<MyView>)`, which gives a much shorter error than a failed pipeline.

## Common mistakes

- **Returning a view of a local container.** Move the container into the pipeline, or return the container.
- **Capturing by reference** in a view that outlives the function.
- **Looping twice over an expensive view.** Store the result once.
- **Putting `take` before `filter`.** It then looks at the first n items, not the first n matches.
- **Modifying items through a `filter`** so that they stop matching. Doing it and then moving on is undefined behaviour in general.

## In an interview

You may be asked to rewrite a loop with ranges, or to say what's wrong with a function that returns a view. Check two things aloud: who owns the source, and what each lambda captured.

A sentence worth having ready: "Views are lazy, so everything they refer to has to outlive the last time they're read, not just the line that builds them."
