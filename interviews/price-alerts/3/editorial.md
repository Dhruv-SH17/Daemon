The state needs one mutex. The question is what happens while it's held.

```
lock -> take out everything that fires -> unlock -> call the client
```

Calling `fire` with the lock held fails in three ways, in rising order of difficulty:

1. The client calls `add`, which locks the same `std::mutex` again. That's undefined behaviour, and in practice a deadlock.
2. A `recursive_mutex` fixes that, but the client then waits for another thread, which is waiting for the lock. That's a deadlock again.
3. The client is just slow. Every trade and every other client waits for it.

Taking the alerts out first also settles the race with `cancel`. Whichever of the two gets the lock first wins, and the other finds nothing. If you look up what fires under one lock and remove it under another, a cancel can get in between, return `true`, and the alert still fires.

**What you've given up.** A call can now happen after the world has moved on. The client may have been told that `cancel` returned `false`, and only then receive the call. Two trades on different threads can also make their calls in either order. Say so, because clients need to know.

**Follow-up: what if a client is slow?** The trade thread is still stuck in its call. The usual answer is to push the fired ids to a queue, and have another thread make the calls.
