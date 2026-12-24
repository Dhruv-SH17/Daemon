## Prerequisites

**What you should already know**

- How a bounded lock-free queue works
- Release-acquire ordering
- Why formatting text and writing files are too slow for a critical path

**What to study first**

- [`std::bit_cast`](https://en.cppreference.com/w/cpp/numeric/bit_cast), for storing any 64-bit value as raw bits
- [`std::to_chars`](https://en.cppreference.com/w/cpp/utility/to_chars), for formatting numbers without allocating
- Drop policies: what a logger should do when its buffer is full
- In Daemon: problem 32, Bounded MPMC Queue

## Task

Write a logger whose **hot path does almost nothing**. `log()` copies a timestamp, a format id and up to four numbers into a preallocated ring buffer, and returns. A background thread turns the records into text later.

```cpp
class AsyncLogger {
public:
    using Sink = std::function<void(std::string_view line)>;

    AsyncLogger(std::vector<std::string> formats, std::size_t capacity, Sink sink);
    ~AsyncLogger();

    template <LogArg... Args>  // up to 4 arguments, each an integer or a double
    bool log(std::uint64_t timestamp, std::uint32_t format, Args... args) noexcept;

    void flush();
    std::uint64_t dropped() const noexcept;
};
```

The caller passes the timestamp, because it has usually read the clock already.

## Requirements

**Output**

- Each record becomes one line: the timestamp, a space, then the text `formats[format]`. Each `{}` in the text is replaced by the next argument. All other characters are copied as they are, including a lone `{` or `}`.
- Integers are printed in decimal. Doubles are printed in the shortest form that converts back to the same value, as `std::to_chars` does: `0.1`, `101.25`, `3`.
- The background thread calls `sink(line)` once for each line, one call at a time. The line has no newline character. Records logged by one thread are written in the order it logged them.

**The hot path**

- Any number of threads may call `log` at the same time.
- `log` never allocates, formats, waits, or calls the sink. The tests check that it costs less than a third of the time that `snprintf` takes for the same line.

**When the ring is full: drop the new record**

- `log` returns `false`, and `dropped()` goes up by one. Records already accepted are never lost or overwritten.
- A record uses its slot until the sink has returned for it. So while the sink is stuck on one record, a single logging thread can have exactly `capacity` records accepted, including that one.

**Flush and shutdown**

- `flush()` returns when the sink has returned for every record accepted before the call, and those records' slots are free again. Everything the sink did for them is then visible to the caller.
- Other threads may keep logging during a `flush`. It mustn't wait for their later records, so it can't just wait for the ring to become empty.
- The destructor writes every accepted record, then stops the background thread.

## Constraints

- `capacity` is a power of two, and at least 2.
- `format` is a valid index, and the number of arguments matches the number of `{}`.
- The sink never throws, and never calls the logger.
- You may use one shared ring, or one ring of `capacity` records per thread. With a ring per thread, a thread's first call to `log` may allocate.
- No thread is using the logger when it is destroyed.
- Don't use `atomic_thread_fence`, because ThreadSanitizer doesn't support it.

## Example

```cpp
AsyncLogger log({"started", "order {} filled at {}"}, 1024,
                [](std::string_view line) { std::cout << line << '\n'; });
log.log(1000, 0);              // "1000 started"
log.log(1005, 1, 42, 101.25);  // "1005 order 42 filled at 101.25"
log.flush();                   // both lines have been written
```

## Why this matters

A trading system has to record what it did and when, but formatting one line can take longer than deciding to send the order. Low-latency loggers therefore record raw values on the critical thread and do the slow work elsewhere.

It's a good design question because it has no single right answer. What happens when the buffer is full? What does "flushed" mean? What is lost if the process crashes? Here those decisions are made for you, but an interviewer will expect you to defend them.
