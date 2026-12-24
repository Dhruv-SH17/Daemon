## Task

A receiver has noticed that messages are missing. It asks the sender for them with NAKs, short for negative acknowledgements. Build the list of requests.

```cpp
struct Request {
    std::uint64_t first;
    std::uint64_t count;
};

std::vector<Request> build_requests(std::uint64_t next, std::uint64_t end,
                                    std::span<const std::uint64_t> held,
                                    std::uint64_t max_count, std::size_t max_requests);
```

- `next` is the first message not yet delivered. It may or may not be missing.
- `end` is one past the last message known to exist. `next <= end`.
- `held` lists the messages received out of order. It's sorted, without repeats, and every value is at least `next` and below `end`.

## Requirements

- Each request covers messages that are all missing, from `next` up to but not including `end`.
- Requests are in ascending order. Each covers as much as it can: up to the next held message, `end`, or `max_count` messages, whichever comes first. `max_count` is at least 1.
- Return at most `max_requests` requests, keeping the earliest.
- The time must depend on the size of `held` and the number of requests, not on the number of missing messages.

## Example

With `next = 10`, `end = 20`, `held = {12, 13, 17}` and `max_count = 2`:

```
missing:   10 11 | 14 15 16 | 18 19
requests:  {10, 2}, {14, 2}, {16, 1}, {18, 2}
```
