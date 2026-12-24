The sequence is worth memorising: non-blocking socket, `connect`, `EINPROGRESS`, `poll` for `POLLOUT`, then `SO_ERROR`.

The last step is the one people forget. A refused connection also makes the socket writable, because the attempt is over. Without `SO_ERROR`, you'd return a socket that looks connected and fails on first use.

Two smaller points. `close` can change `errno`, so set it afterwards. And after `EINTR`, waiting the full timeout again means that regular signals could extend the wait for ever.

In an event loop you don't call `poll` yourself. Register the socket for `EPOLLOUT`, and do the `SO_ERROR` check when the event arrives. `connect` with an `SO_SNDTIMEO` set is a shorter alternative on Linux, but it isn't portable.
