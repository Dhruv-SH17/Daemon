## Task

A B-tree keeps many sorted keys in each node, so that one step down the tree reads one small block of memory. Write the operations on a single leaf: search it, insert into it, and split it when it's full.

```cpp
template <std::size_t N>
struct Leaf {
    std::array<std::int64_t, N> keys;  // the first count are used, in ascending order
    std::size_t count = 0;
};

template <std::size_t N>
std::size_t count_less(const Leaf<N>& leaf, std::int64_t key);

enum class Inserted { yes, already_there, split };

template <std::size_t N>
Inserted insert(Leaf<N>& leaf, std::int64_t key, Leaf<N>& right);
```

## Requirements

- `count_less` returns how many of the used keys are less than `key`. That's also the position where `key` is, or would go.
- `insert` applies the first case that fits:
  1. The key is already in the leaf. Change nothing and return `already_there`.
  2. There's room. Insert the key, leave `right` alone and return `yes`.
  3. The leaf is full. Keep the lowest `N / 2` keys in `leaf`, and move the rest to `right`. Then insert the new key into `right` if it's greater than `right`'s first key, and into `leaf` otherwise. Return `split`.
- `right` is always an empty leaf when `insert` is called.
- `N` is even, and at least 4. Entries at `count` and beyond hold anything, so never use their values.

## Example

```cpp
Leaf<4> leaf, right;
for (int k : {40, 10, 30, 20}) insert(leaf, k, right);  // each returns yes
count_less(leaf, 30);     // 2
insert(leaf, 25, right);  // split
// leaf is 10 20 25, right is 30 40
```
