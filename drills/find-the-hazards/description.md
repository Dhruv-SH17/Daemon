## Task

Report which data hazards exist between two instructions, where `first` comes before `second` in the program.

```cpp
struct Op { int dst, src1, src2; };   // register numbers, or -1 for none

enum Hazard : unsigned { RAW = 1, WAR = 2, WAW = 4 };

constexpr unsigned hazards(Op first, Op second);          // the flags added together, 0 if none
constexpr unsigned after_renaming(Op first, Op second);   // what's left once registers are renamed
constexpr bool can_swap(Op first, Op second);             // without renaming
```

## Requirements

- **RAW** (read after write): `second` reads a register that `first` writes.
- **WAR** (write after read): `second` writes a register that `first` reads.
- **WAW** (write after write): both write the same register.
- More than one can apply. -1 means that an operand isn't used, so it never causes a hazard.
- `after_renaming` returns the hazards that remain when every write goes to a fresh physical register.
- `can_swap` says whether the two could run in the opposite order, with the same registers, and always give the same result. Ignore memory.

## Example

```cpp
// r1 = r2 + r3, then r4 = r1 + r5
hazards({1, 2, 3}, {4, 1, 5});   // RAW
// r1 = r2 + r3, then r2 = r1 + r1
hazards({1, 2, 3}, {2, 1, 1});   // RAW | WAR
```
