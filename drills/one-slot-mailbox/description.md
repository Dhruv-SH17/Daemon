## Task

Write a mailbox that holds **at most one** item. Any number of threads put items in, and any number take them out.

```cpp
template <class T>
class MailSlot {
public:
    void put(T value);  // waits while the slot is full
    T take();           // waits while the slot is empty
};
```

## Requirements

- Each item put in is taken out exactly once.
- `put` returns once its item is in the slot. It doesn't wait for a consumer to take it.
- Waiting threads **sleep**. They don't use the CPU. The tests measure this.
- `T` is movable. It may be move-only, and may have no default constructor.
- Use a `std::mutex` and `std::condition_variable`.

No thread is still using the mailbox when it's destroyed.

## Example

```cpp
MailSlot<int> slot;
std::thread producer([&] { slot.put(1); slot.put(2); });
slot.take();   // 1
slot.take();   // 2
producer.join();
```
