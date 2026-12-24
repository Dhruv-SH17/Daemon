## Task

Write a `Mailbox` that carries **one** `std::string` from a producer thread to a consumer thread, once.

```cpp
class Mailbox {
public:
    void send(std::string s);           // called once, by the producer
    bool try_receive(std::string& out); // called repeatedly, by the consumer
};
```

## Requirements

- `try_receive` returns `false` and leaves `out` alone until the message has been sent. After that, it moves the message into `out` and returns `true`.
- It returns `true` at most once. Later calls return `false`.
- Neither function waits. Only one thread sends, and only one receives.
- Use a `std::atomic` flag and name the memory order of every operation on it. Don't use locks or `seq_cst`.

## Example

```cpp
Mailbox m;
std::string s;
m.try_receive(s);   // false
m.send("BUY 100");
m.try_receive(s);   // true, s == "BUY 100"
m.try_receive(s);   // false
```
