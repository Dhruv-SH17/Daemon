## Task

Write a scheduler that runs coroutines in turn on one thread. A job gives up its turn with `co_await std::suspend_always{}`.

```cpp
class Scheduler {
public:
    void spawn(Job job);        // adds a job at the back of the queue
    void run();                 // until no jobs are left
    std::size_t run(std::size_t turns);   // at most this many turns
};
```

`Job` is given. It's a coroutine type that pauses before its first line and after its last one. It doesn't free its frame. Whoever holds the handle must call `destroy()`.

## Requirements

- Jobs take turns, in the order they were spawned. One turn is one `resume`. After a turn, an unfinished job goes to the back of the queue.
- A job's frame is destroyed as soon as it finishes, before the next job's turn.
- A job can call `spawn` during its turn. The new job goes in the queue ahead of the job that spawned it, because that one rejoins after its turn.
- `run(turns)` returns the number of turns taken, which is fewer than `turns` only if the jobs ran out. It can be called again to carry on.
- Destroying the scheduler destroys the frames of unfinished jobs.
- A scheduler can't be copied.

## Example

```cpp
Job count(std::string name, int n) {
    for (int i = 1; i <= n; ++i) {
        std::cout << name << i << ' ';
        co_await std::suspend_always{};
    }
}
Scheduler s;
s.spawn(count("a", 2));
s.spawn(count("b", 3));
s.run();   // a1 b1 a2 b2 b3
```
