"What's `sizeof` this struct?" is a common warm-up question, and it has a real purpose. The order in which you declare the members decides how large the object is, how many of them fit on a cache line, and whether the ones you need arrive together. The rules are simple enough to apply by hand.

## Alignment

Every type has an **alignment**: a power of two that its address must be a multiple of. On x86-64 Linux, a basic type's alignment is the same as its size.

| Type | Size | Alignment |
|---|---|---|
| `char`, `bool` | 1 | 1 |
| `short` | 2 | 2 |
| `int`, `float` | 4 | 4 |
| `long`, `double`, pointers | 8 | 8 |

`alignof(T)` gives the figure. The reason is speed: an 8-byte value at a multiple of 8 can never cross from one cache line to the next.

## The layout rules

1. Members are placed in the order you declare them.
2. Each one goes at the next offset that's a multiple of its alignment. The bytes that are skipped are **padding**.
3. The struct's alignment is the largest alignment of any member.
4. The size is rounded up to a multiple of that alignment, so that arrays work.

```cpp
struct A {
    char   side;     // offset 0
                     // 7 bytes of padding
    double price;    // offset 8
    int    qty;      // offset 16
    char   venue;    // offset 20
                     // 3 bytes of padding at the end
};                   // sizeof 24, of which 14 bytes are used
```

Now put the largest alignment first:

```cpp
struct B {
    double price;    // offset 0
    int    qty;      // offset 8
    char   side;     // offset 12
    char   venue;    // offset 13
                     // 2 bytes of padding
};                   // sizeof 16
```

**Sort the members from the largest alignment to the smallest.** For ordinary types, that leaves padding only at the end, which is the best you can do. The compiler isn't allowed to reorder them for you.

A struct inside a struct counts as one member, with its own size and alignment. Its padding isn't reused in C++ for a plain member. (An empty base class is the exception that usually takes no space.)

## Choosing the layout for the cache

Small isn't the only aim. Think in 64-byte lines:

- **Sizes that divide 64** (8, 16, 32, 64) never cross a line, if the array is aligned. In an array of 24-byte objects, a quarter of them cross one, and need two loads instead of one.
- **Hot and cold fields.** Put the members that the fast path uses next to each other at the front, and the rest after them. Even better, keep them in separate arrays.
- **Members that different threads write** belong on [different lines](/learn/cache-coherency).

## Asking for more alignment

`alignas` raises the alignment of a type or a variable:

```cpp
struct alignas(64) Slot { std::uint64_t seq; };
static_assert(sizeof(Slot) == 64);
```

The size goes up as well, because of rule 4. `new` and the standard containers respect this since C++17. Plain `malloc` doesn't: on 64-bit Linux, it guarantees only 16 bytes. Use `std::aligned_alloc`, whose size should be a multiple of the alignment.

To round an address up yourself, where `a` is a power of two and has type `std::uintptr_t`:

```cpp
std::uintptr_t up = (p + a - 1) & ~(a - 1);
```

## Reading unaligned data

A network message has no padding. Its 8-byte price may start at offset 3. This is the tempting way to read it:

```cpp
double px = *reinterpret_cast<const double*>(buf + 3);   // undefined behaviour
```

On x86-64 it usually works, since the hardware accepts unaligned loads. It's still undefined behaviour in C++. The address is misaligned, and there's no `double` object there. The compiler may use an instruction that needs alignment, and other CPUs can fault. Copy the bytes instead:

```cpp
double px;
std::memcpy(&px, buf + 3, sizeof px);   // compiles to one load
```

What does an unaligned load cost? On recent x86-64 cores, next to nothing within a cache line. If it crosses a line it needs both of them, and if it crosses a page it needs two translations. An **atomic** operation that crosses a line is far worse. On x86-64 it can hold up the memory of the whole machine, so never let that happen.

## Packing

`__attribute__((packed))` removes the padding, so the struct matches a wire format byte for byte. The price is that its members may be misaligned. If you form a pointer or reference to one, as in `int& q = msg.qty`, you're back to undefined behaviour, or it won't compile. Read members by value, or use `memcpy` and keep your in-memory structs normal.

## Padding has contents

Padding bytes have unspecified values. So `memcmp` on two structs can say that they differ when every member is equal, and hashing the raw bytes has the same problem. Compare members, or use a defaulted `operator==`.

## Common mistakes

- **Forgetting the padding at the end.** `struct { double d; char c; }` takes 16 bytes, not 9 or 12.
- **Assuming that the compiler reorders members.** It can't.
- **Aligning the member but not checking the size.** Add a `static_assert` on `sizeof` and `offsetof` for any layout that matters.
- **Sending a struct with padding over the network**, or saving it to a file. Another compiler can lay it out differently, and the gaps can leak old memory.

## In an interview

Work out the size aloud, one member at a time: "`char` at 0, then 7 bytes of padding so that the `double` can start at 8, then the `int` at 16. That ends at 20, and it rounds up to 24, because the alignment is 8."

Then improve it without being asked: "Sorting by alignment takes it to 16, so four fit on a cache line instead of about two and a half. If this is a hot struct, I'd also check which members are used together."
