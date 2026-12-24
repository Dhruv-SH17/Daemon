**The lost wakeup.** The flag is atomic, but the waiter's check and its sleep are two steps:

```
waiter: locks, reads set_ == false
setter:                              set_ = true
setter:                              notify_all()   (nobody is asleep yet)
waiter: goes to sleep, and misses it
```

`wait_for` releases the mutex and goes to sleep as **one step**. So if `set` changes the flag under the mutex, it runs either before the check, which then sees `true`, or after the waiter is asleep, when the notification reaches it. Once the mutex guards the flag, it doesn't need to be atomic.

The `notify_all` itself may come after the unlock. It's the **change of state** that needs the lock.

**The spurious wakeup.** With `if`, a wake-up for no reason ends the wait early and returns `false`. The overload with a predicate loops, and keeps the original deadline.

Adding a predicate alone doesn't fix the first bug. The predicate is checked before sleeping too, and the same gap follows it.

**Say it aloud:** "An atomic flag isn't enough with a condition variable. The change must happen under the same mutex that the waiter holds between checking and sleeping."
