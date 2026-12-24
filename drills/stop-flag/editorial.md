A handler can run between any two instructions, including in the middle of `malloc`. If it then calls `malloc`, or `printf`, or takes a lock, it may deadlock or corrupt the heap. Setting a flag is always safe, and the main loop does the rest.

`sigaction` without `SA_RESTART` makes blocked calls fail with `EINTR`, which is how the loop gets to see the flag. The `signal` function in glibc sets `SA_RESTART`, so there the loop would sleep on.

One race remains. If the signal arrives after the check and **before** `read` blocks, the read sleeps with the flag already set. Real servers close that gap by waiting on a `signalfd`, a self-pipe or `ppoll`, or by using a timeout.

**Say it aloud:** "The handler sets a lock-free flag and nothing else. All of the clean-up runs in normal code."
