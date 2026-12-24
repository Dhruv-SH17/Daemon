**Undefined behaviour** (UB) is code for which the C++ standard promises nothing. It doesn't mean "gives a random value". The compiler assumes it never happens, and optimises on that basis, so the damage can appear far from the mistake.

## What the compiler does with it

```cpp
bool can_increment(int q) { return q + 1 > q; }
```

At `-O2`, GCC compiles this to `return true`. Signed overflow is undefined, so the compiler may assume that `q + 1` is always bigger. The same reasoning deletes a null check that comes **after** a dereference:

```cpp
int v = *p;          // p must be valid, then
if (!p) return -1;   // so this can never be true, and is removed
```

That's why "it works in debug" proves nothing.

Two related terms: **unspecified** means that one of several outcomes happens, such as the order in which function arguments are evaluated. **Implementation-defined** means that the compiler must document its choice, such as the size of `long`.

## Arithmetic

- **Signed overflow** is undefined. Unsigned arithmetic wraps by definition. Check **before** you add: for positive `b`, `a > max - b`.
- **Shifting by the width or more**, or by a negative amount. `1 << 32` is undefined for a 32-bit `int`.
- **Division by zero**, and `INT_MIN / -1`.
- **Two unsequenced changes to one variable**, as in `i++ + i++`.

## Memory and lifetime

- Reading or writing outside an array, even by one. You may form a pointer to one past the end, but not dereference it.
- Using an object after its lifetime ends: a freed pointer, an invalidated iterator, a `string_view` into a dead string.
- Reading an uninitialised local variable.
- Dereferencing a misaligned pointer.

A subtle one is `for (int px : snapshot().levels())`, where `levels()` returns a reference into the temporary. Before C++23, the temporary dies before the first iteration.

## Strict aliasing

The compiler may assume that pointers to unrelated types don't refer to the same object:

```cpp
int f(int* i, float* g) { *i = 1; *g = 2.0f; return *i; }   // GCC -O2 returns 1
```

So reading a `float` through an `int*` is undefined, whatever `reinterpret_cast` lets you write. You may read any object's bytes through `char`, `unsigned char` or `std::byte`. To reinterpret a value, use one of these:

```cpp
auto bits = std::bit_cast<std::uint32_t>(price);   // C++20, price is a float
std::memcpy(&header, packet, sizeof header);       // from a byte buffer, any alignment
```

Both compile to a single move for small types. Casting a packet pointer to `Header*` risks both an aliasing violation and a misaligned read. Reading an inactive union member is also undefined in C++, though GCC documents that it works.

## Data races

Two threads that access the same variable without synchronisation, where at least one writes, are UB. Ordinary aligned loads being atomic on x86 doesn't help, because the compiler can cache or reorder them. See [Atomics and memory ordering](/learn/atomics-and-ordering).

## Finding it

| Tool | Finds |
|---|---|
| `-Wall -Wextra` | The obvious cases |
| `-fsanitize=address` | Out-of-bounds access, use after free, leaks |
| `-fsanitize=undefined` | Overflow, bad shifts, misalignment, null |
| `-fsanitize=thread` | Data races |

They only see what your tests run, and none of them reliably finds aliasing violations. Evaluating code in a `constexpr` context catches much of the rest.

## Common mistakes

- **Testing for overflow after it has happened.**
- **Counting down with an unsigned index**: `i >= 0` is always true.
- **`-fno-strict-aliasing` as a fix** instead of `memcpy`.
- **Believing the hardware's behaviour is the language's.** x86 wraps on overflow. C++ doesn't promise to.

## In an interview

You may be shown a snippet and asked what it prints. If it has UB, say so first, name the rule, then say what is likely to happen and how you'd fix it.

Worth saying: "The compiler optimises as if undefined behaviour never happens, so it can delete my check. I'd test before the operation, and run the tests under ASan and UBSan."
