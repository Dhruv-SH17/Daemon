`read` returns what's available now. On a stream, message boundaries don't exist, so one read may give half a message or three of them. Short reads are rare on a quiet test machine and common in production, which is why this bug survives testing.

A caller has to tell three results apart: `n` is a full message, 0 is a clean close between messages, and anything in between means that the peer went away in the middle of one.

A matching `write_all` has the same shape. The usual caller reads a fixed-size header, then the length that the header gives. For many connections on one thread, blocking like this doesn't work: use non-blocking descriptors and a buffer for each, as in [the epoll reader](/problems/epoll-reader).

**Say it aloud:** "TCP is a byte stream, so I loop until I have the whole message."
