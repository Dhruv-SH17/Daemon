## Prerequisites

**What you should already know**

- The sizes of the built-in types on 64-bit Linux
- What `sizeof` and `alignof` return
- That memory moves between RAM and the CPU cache in lines, usually of 64 bytes

**What to study first**

- [Object alignment and padding](https://en.cppreference.com/w/cpp/language/object#Alignment)
- [`alignas`](https://en.cppreference.com/w/cpp/language/alignas), for asking for a stricter alignment
- [Fixed-width integers](https://en.cppreference.com/w/cpp/types/integer) and their ranges
- [Enumerations](https://en.cppreference.com/w/cpp/language/enum), and how to choose an underlying type
- [`constexpr` functions](https://en.cppreference.com/w/cpp/language/constexpr), for part 2

## Task

The compiler keeps struct members in the order you declare them, and inserts unused bytes, called padding, so that each one is correctly aligned. This exercise has two parts.

## Part 1: shrink the order

This struct takes 56 bytes:

```cpp
enum class Side { Buy, Sell };
enum class OrderType { Limit, Market, Stop, Iceberg };

struct Order {
    Side side;
    std::uint64_t id;
    OrderType type;
    std::int64_t price;
    int instrument;
    std::int64_t timestamp;
    long long quantity;
};
```

Change it so that `sizeof(Order)` is 32, and so that a normally created `Order` never crosses a 64-byte cache line. You may reorder the members, change their types, change the underlying types of the enums, and set the struct's alignment.

Keep every member name and enumerator. Each member must still hold its full range:

| Member | Range |
|---|---|
| `id` | any unsigned 64-bit value |
| `price` | any signed 64-bit value, in ticks |
| `timestamp` | nanoseconds since 1970, up to the year 2200 |
| `quantity` | 0 to 4,000,000,000 |
| `instrument` | 0 to 60,000 |

Packing (`#pragma pack` or `__attribute__((packed))`) is not allowed.

## Part 2: compute a layout

```cpp
struct Field  { std::size_t size, align; };
struct Layout { std::size_t size, align, padding; };

constexpr Layout layout_of(std::span<const Field> fields);
constexpr std::size_t smallest_size(std::span<const Field> fields);
```

- `layout_of` returns the size, alignment and total padding of a struct whose members are `fields`, in that order. Padding includes any at the end.
- `smallest_size` returns the smallest struct size that any reordering of `fields` can give.
- With no fields, `layout_of` returns `{0, 1, 0}` and `smallest_size` returns 0. (A real empty struct has size 1.)
- Both must work in constant expressions.

Every `align` is a power of two, and every `size` is a non-zero multiple of its `align`, as for real C++ types.

## Example

```cpp
// struct { char a; double b; short c; };
constexpr Field fields[] = {{1, 1}, {8, 8}, {2, 2}};
layout_of(fields);      // {24, 8, 13}
smallest_size(fields);  // 16
```

## Why this matters

Memory moves between RAM and the caches in 64-byte lines on x86-64. At 32 bytes, two orders share each line, so a scan over many orders reads a little over half as much memory as it did at 56 bytes. An order that crosses a boundary needs two lines instead of one.

"What is `sizeof` this struct, and how would you shrink it?" is a common warm-up in low-latency interviews.
