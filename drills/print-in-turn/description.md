## Task

`n` threads, numbered `0` to `n - 1`, must act in strict rotation. Write the class that makes them take turns.

```cpp
class TurnTaker {
public:
    explicit TurnTaker(int n);

    // Waits for this thread's turn, calls f(), then passes the turn on.
    template <class F>
    void take_turn(int id, F&& f);
};
```

## Requirements

- The first turn belongs to thread `0`, then `1`, and so on. After `n - 1` it goes back to `0`.
- Each call to `f` finishes before the next one starts, and sees everything the earlier ones wrote.
- Waiting threads sleep.

`n` is at least 1. Only one thread uses each `id`. `f` doesn't throw, and doesn't use the `TurnTaker`.

## Example

```cpp
TurnTaker turns(3);
// Each of three threads runs this, with its own id:
for (int i = 0; i < 2; ++i) turns.take_turn(id, [&] { std::cout << id; });
// Always prints 012012
```
