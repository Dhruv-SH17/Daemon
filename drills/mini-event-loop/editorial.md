Waiting is the easy part. The bugs are in what callbacks may do to the loop while it walks through a batch:

- **Stale events.** The first callback removes the second descriptor, but its event is already in the array. Looking it up just before the call solves that.
- **Reused numbers.** A callback closes descriptor 7 and accepts a new connection, which also gets number 7. A stale event for 7 would now reach the new connection. A fresh number for each registration tells them apart.
- **Removing itself.** Erasing the entry destroys the `std::function` that is running, along with its captures. The `shared_ptr` copy keeps it alive until the call returns.

Level-triggered epoll suits a general loop: if a callback reads only part of the data, the next wait reports the descriptor again.

**Say it aloud:** "I key events by a registration id, because descriptor numbers get reused within a batch."
