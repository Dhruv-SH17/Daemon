## Approach

Split the work into three layers:

1. `poll_once` waits, and closes connections that are finished.
2. `drain` calls `read` until it has a reason to stop.
3. `parse` cuts complete frames out of the bytes received so far.

Each descriptor has its own buffer of unparsed bytes. All of them share one read buffer, since only one is read at a time.

## Why you must read until EAGAIN

Level-triggered epoll reports a descriptor on every call while data is waiting. Edge-triggered epoll reports it when new data arrives. If you read once and stop, the bytes left behind cause no new event. The connection stalls until the peer sends something else. If the peer is waiting for your reply, that never happens.

Draining also requires non-blocking mode. The last `read` finds nothing, and on a blocking descriptor it would stop the whole thread.

| Result of `read` | Meaning | Action |
|---|---|---|
| Above 0 | Some bytes, perhaps fewer than you asked for | Parse, then read again |
| 0 | The peer closed the stream | Finish: `eof`, or `truncated` if bytes are left over |
| `EAGAIN` | Drained | Go back to `epoll_wait` |
| `EINTR` | A signal arrived first | Try again |
| Any other error | The connection is broken | Finish with `error` |

## Details that catch people out

- **EOF arrives with data.** If the peer writes and closes, one event covers both. The drain loop reads the data first and then sees 0. Acting on `EPOLLHUP` before reading would lose the last frames.
- **Check the length early.** Without a limit, a corrupt or hostile header can make you reserve 4 GB.
- **Reused numbers.** The kernel gives out the lowest free descriptor number, so a new connection often gets the number just closed. Drop the old state before you close the descriptor.
- **Closing removes the descriptor from epoll**, but only once every duplicate of it is closed. After `dup` or `fork`, call `EPOLL_CTL_DEL` yourself.
- **Erasing after each frame is quadratic.** Parse all the complete frames first, then erase the consumed bytes once.

## Complexity

Each byte is copied from the kernel, then into the connection's buffer. Moving the partial frame to the front after each read costs at most the size of that frame. Memory for a connection is at most about one maximum frame plus one read.

## Follow-up questions

- **How would you avoid the second copy?** Read straight into the connection's own buffer, and parse in place. Or parse directly from the shared buffer, and save only the partial frame at the end.
- **Can one busy connection starve the others?** Yes, because draining has no limit. Cap the bytes read for each turn. If you stop early, keep the descriptor on your own ready list, because epoll won't report it again.
- **When is level-triggered better?** It's simpler and more forgiving, because unread data is reported again. Edge-triggered saves repeated wake-ups for a descriptor you already know is ready.
- **What does `EPOLLONESHOT` do?** It disables the descriptor after one event until you re-arm it. This stops two threads handling the same connection at once.
- **What do low-latency systems do instead?** They often keep a thread spinning on non-blocking reads, or bypass the kernel with a user-space network stack, which avoids the cost of sleeping and waking.
