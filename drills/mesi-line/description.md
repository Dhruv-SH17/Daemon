## Task

Simulate the MESI protocol for **one** cache line that several cores use.

```cpp
enum class State { Modified, Exclusive, Shared, Invalid };

class MesiLine {
public:
    explicit MesiLine(int cores);      // every core starts Invalid
    void read(int core);
    void write(int core);
    void evict(int core);              // the core drops the line from its cache
    State state(int core) const;
    int writebacks() const;            // times that a Modified copy was written back
    int invalidations() const;         // copies in other cores that a write removed
};
```

## Requirements

- **Read.** If the core has the line, nothing changes. If not, and no other core has it, the core gets it `Exclusive`. If another core has it, every copy becomes `Shared`, including the new one.
- **Write.** The core ends up `Modified`, and every other copy becomes `Invalid`. Each copy removed adds 1 to `invalidations`.
- **Evict.** The core becomes `Invalid`. The other cores don't notice, so a lone `Shared` copy stays `Shared`.
- **Write-backs.** A `Modified` copy is written back whenever it stops being `Modified`: when another core reads or writes the line, or when it's evicted. Each adds 1 to `writebacks`.
- Core numbers are always valid.

## Example

```cpp
MesiLine line(2);
line.read(0);   // core 0: Exclusive
line.write(0);  // core 0: Modified, with nothing to invalidate
line.read(1);   // both Shared, 1 writeback
line.write(1);  // core 0 Invalid, core 1 Modified, 1 invalidation
```
