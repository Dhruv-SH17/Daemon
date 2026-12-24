## Task

Count the cycles that a program takes on the classic in-order pipeline with five stages: fetch (IF), decode (ID), execute (EX), memory (MEM) and write-back (WB).

```cpp
enum class Kind { Alu, Load, Store };
struct PipeOp { Kind kind; int dst, src1, src2; };   // registers 0 to 31, or -1 for none

int total_cycles(std::span<const PipeOp> program, bool forwarding);
```

## Requirements

- One instruction is fetched per cycle, and each stage takes one cycle. With no stalls, `n` instructions take `n + 4` cycles. An empty program takes 0.
- Instructions stay in order. If one stalls, every later one waits behind it.
- **Without forwarding**, an instruction reads its registers in ID. It can do that in the same cycle as the producer's WB, but not before.
- **With forwarding**, a result can be passed straight to a later instruction's EX. An ALU result is ready for the very next cycle after the producer's EX. A load's result is ready after its MEM, one cycle later.
- Every source register is needed at the start of EX, including those of a store. Stores have `dst == -1`.
- A register that no earlier instruction in the program writes is always ready.

## Example

```cpp
// r1 = load [r2], then r3 = r1 + r4
std::vector<PipeOp> p{{Kind::Load, 1, 2, -1}, {Kind::Alu, 3, 1, 4}};
total_cycles(p, true);    // 7: one stall
total_cycles(p, false);   // 8: two stalls
```

```
cycle            1    2    3    4    5    6    7
load r1          IF   ID   EX   MEM  WB
add r3 (forw.)        IF   ID   --   EX   MEM  WB
```
