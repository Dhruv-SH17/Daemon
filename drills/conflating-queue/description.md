## Task

A slow consumer doesn't need every quote. It needs the latest one for each symbol. Replacing a waiting update with a newer one for the same symbol is called **conflation**. Write a queue that does it.

```cpp
struct Quote { std::int64_t bid = 0; std::int64_t ask = 0; };

class ConflatingQueue {
public:
    explicit ConflatingQueue(std::size_t symbols);

    void publish(std::uint32_t symbol, Quote q);
    bool pop(std::uint32_t& symbol, Quote& q);  // false if nothing is waiting
    std::size_t waiting() const;
};
```

## Requirements

- Symbols are numbered from 0 to `symbols - 1`.
- At most one quote is waiting for each symbol. Publishing again before it's popped replaces the quote, and the symbol **keeps its place** in the queue.
- `pop` returns the symbol that has been waiting longest, with its latest quote. If nothing is waiting, it leaves its arguments alone.
- After a symbol is popped, publishing it again puts it at the back.
- `publish` and `pop` take O(1) time. No memory is allocated after construction.
- The queue is used by one thread. Making it safe for two is a separate problem.

## Example

```cpp
ConflatingQueue q(10);
q.publish(3, {100, 101});
q.publish(7, {50, 52});
q.publish(3, {101, 102});  // replaces the first quote
q.pop(s, quote);           // 3, {101, 102}
q.pop(s, quote);           // 7, {50, 52}
q.pop(s, quote);           // false
```
