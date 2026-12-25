## Task

`Sender` submits orders through a `Gateway`, and tries again when the exchange is busy. You can't make a real exchange busy on demand, so write a **fake** gateway, and use it to test the sender.

```cpp
enum class Reply { accepted, busy, rejected };

struct Gateway {  // given, don't change it
    virtual ~Gateway() = default;
    virtual Reply send(int order_id) = 0;
};

// Sender is the version being tested. It has:
//     Sender(Gateway& gateway, int max_attempts);
//     bool submit(int order_id);
template <class Sender>
void check_sender(auto& expect);
```

`submit` follows these rules:

- It calls `send` with the order's id, and looks at the reply.
- `accepted`: it returns `true` at once.
- `rejected`: it returns `false` at once. Sending it again wouldn't help.
- `busy`: it tries again at once, until it has made `max_attempts` calls in all for this order. Then it returns `false`.
- Each call to `submit` starts again with the full number of attempts.

Two versions are correct, and seven have a bug.

## How your checks report

- Call `expect(condition, "what you checked")`. If the condition is false, the version is rejected. The text is shown if you reject a correct version.
- `expect` doesn't stop the function, so later checks still run.
- An exception that escapes from your function also rejects the version.

## Requirements

- `max_attempts` is at least 1. Don't test 0 or less.
- The gateway must outlive the sender.
- Write the fake inside `check_sender` or beside it. A broken version may call `send` more often than you planned, so your fake must cope.

## Example

```cpp
AlwaysAccepts gateway;  // your own class, derived from Gateway
Sender sender(gateway, 3);
expect(sender.submit(7), "an accepted order succeeds");
```
