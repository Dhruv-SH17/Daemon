## Task

Some exchanges publish only the best few price levels, and describe each change by its **position**: "insert a level at position 2", "remove position 0". Write the book that applies those updates.

```cpp
enum class Side { buy, sell };
enum class Action { insert, change, remove };
struct Level { std::int64_t price; std::uint32_t qty; };
struct Update { Action action; Side side; std::size_t position; Level level; };

template <std::size_t Depth>
class DepthBook {
public:
    bool apply(const Update& u);
    std::span<const Level> side(Side s) const;  // best first
};
```

## Requirements

Position 0 is the best price. Let `n` be the number of levels now on that side.

| Action | Valid if | Effect |
|---|---|---|
| `insert` | `position <= n` and `position < Depth` | The levels from `position` on move one place down. If the side was full, the last one drops off. The new level goes in the gap |
| `change` | `position < n`, and `level.price` is the price already there | The quantity there becomes `level.qty` |
| `remove` | `position < n` | The levels after `position` move one place up. `level` is ignored |

- An `insert` must also leave the prices strictly in order, best first: bids falling, asks rising.
- If an update isn't valid, `apply` returns `false` and changes nothing. Otherwise it returns `true`. In a real system, `false` means that the book is corrupt and needs a new snapshot.
- No memory is allocated.

## Example

```cpp
DepthBook<3> book;
book.apply({Action::insert, Side::buy, 0, {100, 5}});
book.apply({Action::insert, Side::buy, 1, {98, 5}});
book.apply({Action::insert, Side::buy, 1, {99, 7}});   // bids: 100, 99, 98
book.apply({Action::insert, Side::buy, 0, {101, 1}});  // bids: 101, 100, 99
book.apply({Action::insert, Side::buy, 0, {90, 1}});   // false: 90 isn't better than 101
```
