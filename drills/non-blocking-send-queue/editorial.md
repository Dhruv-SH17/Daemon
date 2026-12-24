The order rule is the heart of it: once anything is waiting, new messages must join the back of the queue, even if the socket has room by now. Sending directly at that point puts bytes in the middle of an earlier message, and the peer's parser fails somewhere far from the cause.

With epoll, ask for `EPOLLOUT` only while `pending() > 0` if you use level-triggered mode. A socket with room is always writable, so an event you don't need would wake you constantly.

The queue has no limit here, which isn't safe in production. If the peer stops reading, memory grows for ever. Choose a limit, and decide what happens at it: usually disconnect the slow client. For an order gateway, a growing queue is itself an alarm, because orders that wait are stale. It can be better to refuse new ones than to send them late.

**Say it aloud:** "Send directly if nothing is queued, otherwise append. On `EAGAIN`, keep the rest and wait for the socket to be writable."
