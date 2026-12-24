## Prerequisites

**What you should already know**

- Basic class and function templates
- What a type trait such as `std::is_same_v` does
- Function pointers

**What to study first**

- [Template parameter packs](https://en.cppreference.com/w/cpp/language/parameter_pack) and [fold expressions](https://en.cppreference.com/w/cpp/language/fold)
- [Partial template specialisation](https://en.cppreference.com/w/cpp/language/partial_specialization)
- [`constexpr` functions](https://en.cppreference.com/w/cpp/language/constexpr), including ones that fill an array
- [`std::memcpy`](https://en.cppreference.com/w/cpp/string/byte/memcpy), for reading a struct from raw bytes safely

## Task

A **type list** is a class template that exists only to carry a list of types. The compiler can search it, edit it, and generate code from it, all before the program runs. Write some basic list operations, then use a list to generate a message dispatcher.

```cpp
template <class... Ts> struct TypeList {};
template <auto... Vs>  struct ValueList {};

inline constexpr std::size_t  npos = static_cast<std::size_t>(-1);
inline constexpr std::uint8_t kNoMessage = 0xFF;

template <class List, class T> inline constexpr bool        contains_v;
template <class List, class T> inline constexpr std::size_t index_of_v;
template <class List>          using remove_adjacent_duplicates_t;

template <class List> inline constexpr std::array<std::uint8_t, 256> type_table;

template <class List, class Handler>
bool dispatch(std::span<const std::byte> packet, Handler&& handler);
```

## Part 1: lists

- `contains_v<List, T>` is `true` if `T` is one of the types in the `TypeList`. Types must match exactly: `int` and `const int` are different.
- `index_of_v<List, T>` is the position of the first `T`, counting from 0, or `npos` if there isn't one.
- `remove_adjacent_duplicates_t<List>` is the `ValueList` with each run of equal neighbours reduced to one value. Equal values that aren't neighbours all stay.

## Part 2: message dispatch

Each message type is a struct with a unique one-byte code:

```cpp
struct Cancel {
    static constexpr std::uint8_t kType = 'X';
    std::uint64_t order_id;
};
```

- `type_table<List>` maps every possible code to the position of its message in the list, or to `kNoMessage`. It's computed at compile time.
- `dispatch<List>(packet, handler)` decodes one packet. The first byte is the code. The bytes of the message struct follow immediately after it.
  - If the code belongs to a message `M` in the list, and the packet has at least `sizeof(M)` bytes after the code, call `handler(m)` once, with `m` a `const M&`, and return `true`. Ignore any extra bytes.
  - Otherwise, return `false` without calling the handler. This covers an empty packet, an unknown code, and a packet that's too short.

## Constraints

- Any list may be empty. Value lists have up to 300 values, all of the same type.
- Message lists have at most 200 types, with no repeated codes. Codes can be any value from 0 to 255.
- Messages are trivially copyable and default-constructible. Fields are in the machine's own byte order.
- A packet can start at any address, so don't assume that the message is aligned.
- The handler accepts every message type in the list, may keep state, and may not be copyable. Its return value is ignored.

## Example

```cpp
using L = TypeList<int, char, int>;
contains_v<L, char>;   // true
index_of_v<L, int>;    // 0
index_of_v<L, double>; // npos

remove_adjacent_duplicates_t<ValueList<1, 1, 2, 2, 2, 1>>;  // ValueList<1, 2, 1>

using Messages = TypeList<AddOrder, Cancel>;
type_table<Messages>['X'];          // 1
dispatch<Messages>(packet, handler);  // calls handler(const Cancel&) if packet starts with 'X'
```

## Why this matters

Exchange protocols define dozens of message types, each marked by a code in its header. With a type list, you add a message in one place, and the compiler generates the table and the decoding code.

Interviewers use the list operations to check that you can read and write templates: partial specialisation, parameter packs and `constexpr`. The dispatcher shows whether you know why anyone would want them.
