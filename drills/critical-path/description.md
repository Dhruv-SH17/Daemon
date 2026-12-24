## Task

An out-of-order core can start an instruction as soon as its inputs are ready. Work out the two limits on how quickly a piece of code can run.

```cpp
struct Instr {
    int latency;            // cycles from start to result, at least 1
    std::vector<int> deps;  // indices of earlier instructions whose results it needs
};

int critical_path(std::span<const Instr> code);
int min_cycles(std::span<const Instr> code, int width);
```

## Requirements

- `critical_path` returns the cycles until every result is ready, if any number of instructions can start in the same cycle. An instruction that needs a result can start in the cycle in which that result is ready, so a chain of two 3-cycle instructions takes 6.
- `min_cycles` also allows for a core that starts at most `width` instructions per cycle. Return the larger of the critical path and the number of cycles needed to start them all.
- No instructions take 0 cycles. `width` is at least 1.

## Example

Loading two values (4 cycles each), multiplying them (3), and adding the product to a total (2):

```cpp
std::vector<Instr> code{{4, {}}, {4, {}}, {3, {0, 1}}, {2, {2}}};
critical_path(code);   // 9
min_cycles(code, 4);   // 9: limited by the dependencies
```
