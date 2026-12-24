## Task

Record a series of P&L (profit and loss) marks that can be undone, and report the lowest mark still in the log.

```cpp
class PnlLog {
public:
    void record(std::int64_t pnl);
    bool undo();                                // remove the latest mark
    std::optional<std::int64_t> latest() const;
    std::optional<std::int64_t> lowest() const;
};
```

## Requirements

- `undo` returns `false`, and does nothing, if the log is empty.
- `latest` and `lowest` return `std::nullopt` if the log is empty.
- `lowest`, `latest` and `undo` are O(1), and `record` is amortised O(1).

## Example

```cpp
PnlLog log;
log.record(5);
log.record(-3);
log.record(4);
log.lowest();   // -3
log.undo();
log.undo();
log.lowest();   // 5
```
