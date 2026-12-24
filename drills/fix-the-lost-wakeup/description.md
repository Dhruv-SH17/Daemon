## Task

An `Event` starts unset. `set` sets it for good and wakes everyone who waits. About once in many thousands of runs, a waiter sleeps for its whole timeout although the event is already set. **Find the bug and fix it.**

```cpp
class Event {
public:
    void set() {
        set_ = true;
        changed_.notify_all();
    }

    // Returns true once the event is set, or false if it isn't set within t.
    bool wait_for(std::chrono::milliseconds t) {
        std::unique_lock lock(mutex_);
        if (!set_) changed_.wait_for(lock, t);
        return set_;
    }

private:
    std::mutex mutex_;
    std::condition_variable changed_;
    std::atomic<bool> set_{false};
};
```

## Requirements

- `wait_for` returns `true` promptly once the event is set, whenever that happens. It returns at once if it was set earlier.
- It returns `false` only after the full time has passed without the event being set. A spurious wake-up mustn't end the wait early.
- Waiting threads sleep. Don't poll with a short timeout.
- Keep the interface. You may change the types of the private members.

There are two bugs. The tests can only catch one of them reliably, so look for the other yourself.

## Example

```cpp
Event e;
e.wait_for(std::chrono::milliseconds(5));     // false
e.set();
e.wait_for(std::chrono::milliseconds(5000));  // true, at once
```
