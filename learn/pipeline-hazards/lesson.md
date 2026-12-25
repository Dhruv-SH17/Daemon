A pipeline is at its best when an instruction starts in every cycle. A **hazard** is anything that prevents that. There are three kinds, and "name the pipeline hazards" is a standard question. The better question behind it is what the hardware does about each one, because what's left over is what you pay for.

This lesson follows on from [Pipelines and out-of-order execution](/learn/cpu-pipeline). It uses the same five stages: fetch (IF), decode (ID), execute (EX), memory (MEM) and write-back (WB).

## Data hazards

An instruction needs a value that isn't ready yet.

```
add r1, r2, r3     ; r1 = r2 + r3
sub r4, r1, r5     ; needs r1
```

The `add` writes `r1` in its last stage, in cycle 5, but the `sub` wants to read it in cycle 3. If nothing is done, the `sub` has to wait. A wasted cycle like this is called a **stall** or a **bubble**.

There are three ways for two instructions to collide over a register:

| Name | Meaning | Example | Real? |
|---|---|---|---|
| **RAW**, read after write | The second reads what the first writes | `r1 = ...` then `... = r1` | Yes, a value is passed on |
| **WAR**, write after read | The second overwrites something the first reads | `... = r1` then `r1 = ...` | No, it only reuses a name |
| **WAW**, write after write | Both write the same register | `r1 = ...` then `r1 = ...` | No, it only reuses a name |

RAW is a **true dependency**. The other two exist because there are few register names (16 general ones on x86-64), so the compiler has to reuse them. They only matter to a core that runs instructions out of order.

## Fix 1: forwarding

The result of the `add` exists at the end of its EX stage. It just hasn't been written to the register yet. **Forwarding** (or bypassing) sends it straight to the EX stage of the next instruction.

```
cycle            1    2    3    4    5    6
add r1           IF   ID   EX   MEM  WB
sub r4 (uses r1)      IF   ID   EX   MEM  WB
                                ^ r1 comes directly from the add
```

No stall at all. Without forwarding, the `sub` would have to wait for the write-back, and lose 2 cycles.

One case is left. A **load** gets its data at the end of MEM, one stage later. An instruction right behind it still loses a cycle, even with forwarding. This is the **load-use hazard**:

```
cycle            1    2    3    4    5    6    7
load r1          IF   ID   EX   MEM  WB
sub r4 (uses r1)      IF   ID   --   EX   MEM  WB
```

Compilers hide it by putting something useful in the gap. On a modern core the same thing appears as the 4 to 5 cycle latency of an L1 hit.

## Fix 2: renaming

An out-of-order core has far more physical registers than names, often several hundred. Each time that an instruction writes `r1`, the core gives it a **new** physical register, and points later readers at that one. This is **register renaming**, and it removes WAR and WAW completely. Two iterations of a loop can overlap even though both use `r1`, as they really have different registers.

Only RAW remains. That's why the critical path is what counts.

## Structural hazards

Two instructions need the same piece of hardware in the same cycle. The core has more execution units, but not unlimited ones. The usual example is the divider. It's **not fully pipelined**, so if one division keeps it busy for 10 cycles, four independent divisions take about 40, although no value passes between them.

The fix is more hardware, or using less of it. Replace four divisions by the same number with one division and four multiplications.

## Control hazards

After a conditional branch, the core doesn't know which instruction comes next until the comparison has executed. By then, it has already fetched many more. Waiting would cost over 10 cycles for each branch, and there's one every 5 to 10 instructions in ordinary code.

So the core guesses, and carries on. If the guess was wrong, it throws the work away and starts again from the right place. That's a **flush**, and it costs about 15 to 20 cycles. [Branch prediction](/learn/branch-prediction) covers this one.

## Hazards through memory

Registers are easy to compare, because their names are in the instruction. Memory is harder, since the core doesn't know an address until it has been computed.

A store first waits in the **store buffer** before it goes to L1. If a later load wants the same bytes, the core hands them over directly from there. This is **store-to-load forwarding**, and it takes about as long as an L1 hit.

It works when one earlier store holds all the bytes that the load wants. If you write two 4-byte halves and then read all 8 bytes, the load has to wait for both stores to reach L1. That's a **store forwarding stall**, of 10 cycles or more. It happens in real code that fills a struct field by field, and then copies or compares it as one block. Build the value in a register, and store it once.

## Working out the cost

**CPI** is cycles per instruction, the inverse of IPC. Start from the ideal figure, and add what each hazard costs per instruction:

```
CPI = ideal + (how often it happens) * (cycles each time) + ...
```

With an ideal CPI of 1, where 20% of instructions are branches, 5% of those are mispredicted, and each costs 15 cycles, it's 1 + 0.2 * 0.05 * 15 = 1.15.

## Common mistakes

- **Mixing up RAW and WAR.** Read the name as a story: "read after write" means that the *second* instruction reads.
- **Saying that forwarding removes all data stalls.** The load-use case remains.
- **Applying five-stage numbers to a real x86 core.** The model teaches the ideas. Real pipelines have 15 to 20 stages and run out of order.

## In an interview

Give the three kinds, with one fix each: "Data hazards are handled by forwarding and renaming, structural ones by adding units, and control hazards by prediction." Then show that you know what's left: "Renaming can't help a true dependency, so chains of RAW still cost their full latency, and a mispredicted branch still costs a flush."
