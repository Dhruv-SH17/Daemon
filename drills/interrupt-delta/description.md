## Task

You have two snapshots of `/proc/interrupts`, taken a few seconds apart. Report which interrupts arrived on one CPU in between.

```cpp
struct IrqRise {
    std::string irq;          // the label, without its colon: "24" or "LOC"
    std::uint64_t rise;       // how many more arrived on this CPU
    std::string description;  // the text after the counts, trimmed
};

std::vector<IrqRise> interrupts_on(std::string_view before, std::string_view after, int cpu);
```

## Format

```
           CPU0       CPU2
 24:         10          5  PCI-MSI 1-edge  eth0-rx-0
LOC:       1000       2000  Local timer interrupts
ERR:          3
```

- The first line names the CPUs. **Offline CPUs are missing**, so the third CPU isn't always the third column.
- Every other line has a label, a colon, one count for each CPU in the header, then a description. The description may be empty.
- A row with fewer counts than CPUs is a total for the whole machine. Ignore it.

## Requirements

- Return only the interrupts whose count for `cpu` went up, with the largest rise first. Put equal rises in order of label, compared as strings.
- A row that's only in `after` counts as having been 0 in `before`. Take the description from `after`. Trim spaces at both ends, and keep those inside.
- Both snapshots list the same CPUs. If `cpu` isn't among them, return an empty vector.

## Example

If CPU2's `LOC` count goes from 2000 to 2250, and `24` goes from 5 to 6, then `interrupts_on(before, after, 2)` returns `LOC` with a rise of 250, then `24` with a rise of 1.
