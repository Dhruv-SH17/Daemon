Sometimes you really do have to try everything. Backtracking does that in an organised way, and lets you give up early on hopeless branches. Bits let you store a small set in one integer, which makes some of those searches far faster.

**Recognise backtracking by** "list all", "every way" or n up to about 20. **Recognise bits by** "appears once", "without extra memory", or subsets of a small set.

## Backtracking

Build an answer one choice at a time: **choose, explore, undo**.

```cpp
// Every subset of `items`.
void subsets(const std::vector<int>& items, std::size_t first, std::vector<int>& chosen, std::vector<std::vector<int>>& out) {
    out.push_back(chosen);
    for (std::size_t i = first; i < items.size(); ++i) {
        chosen.push_back(items[i]);           // choose
        subsets(items, i + 1, chosen, out);   // explore
        chosen.pop_back();                    // undo
    }
}
```

Small changes give the other common versions:

| You want | Change |
|---|---|
| Each item used at most once | Recurse with `i + 1` |
| Items can be reused | Recurse with `i` |
| Every ordering | Start from 0 each time, and skip items already used |
| No repeated subsets when the input has equal items | Sort, then skip `items[i] == items[i - 1]` when `i > first` |

There are 2^n subsets and n! orderings: about a million subsets for n = 20, but 3.6 million orderings already at n = 10.

**Pruning** means abandoning a branch as soon as it can't succeed. If the items are sorted and this one is too large for what's left, so are all the later ones, so stop the loop. It often makes a huge difference in practice, though the worst case is still exponential.

## Bits

| Expression | Meaning |
|---|---|
| `x >> i & 1` | Bit i |
| `x \| 1u << i` | Set bit i |
| `x & ~(1u << i)` | Clear bit i |
| `x & (x - 1)` | Clear the lowest set bit |
| `x & -x` | Keep only the lowest set bit |
| `std::popcount(x)` | Number of set bits |
| `std::countr_zero(x)` | Position of the lowest set bit |

The last two are in `<bit>`, and accept only unsigned types. A power of two has one set bit, so `x != 0 && (x & (x - 1)) == 0`, or `std::has_single_bit(x)`.

**Exclusive or** (XOR, `^`) cancels pairs: `x ^ x` is 0, and order doesn't matter. If every ID appears twice except one, XOR them all and that one is left.

## Subsets as integers

With n items, each number from 0 to 2^n - 1 is a subset: bit i says whether item i is in it.

```cpp
// The largest total of any subset that is at most `limit`. For up to about 20 items.
long long best_subset(const std::vector<long long>& v, long long limit) {
    long long best = 0;
    for (std::uint32_t set = 0; set < std::uint32_t{1} << v.size(); ++set) {
        long long sum = 0;
        for (std::uint32_t rest = set; rest; rest &= rest - 1) sum += v[std::countr_zero(rest)];
        if (sum <= limit) best = std::max(best, sum);
    }
    return best;
}
```

A subset can also be the state of a [dynamic programme](/learn/dynamic-programming). To assign n orders to n venues, all that matters is **which** venues are taken, not by whom. That's 2^n states instead of n! orderings. For n = 16, it's 65,536 against about 2 x 10^13.

## Common mistakes

- **Forgetting to undo.** Every change made before the recursive call needs reversing after it.
- **Copying the partial answer at each step.** Pass one vector by reference.
- **`1 << 40`.** The 1 is a 32-bit `int`, so this is undefined behaviour. Write `std::uint64_t{1} << 40`.
- **Precedence.** `x & 1 == 0` means `x & (1 == 0)`. Add brackets.
- **`std::countr_zero(0u)`** returns the width of the type, so check for 0 before using it as an index.

## In an interview

Give the size of the search first: "There are 2^n subsets, and n is at most 20, so about a million. That's fine." Then say how you avoid repeats and what you prune. For a bit trick, explain why it works: "Subtracting 1 flips the lowest set bit and the zeros below it, so the `&` clears it."
