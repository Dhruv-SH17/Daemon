Four separate bugs hide in those two one-line functions:

- **Partial transfers.** Both calls return how much they moved. Loop, and advance by that amount.
- **End of stream.** `recv` returning 0 isn't "nothing yet". It means the peer has finished sending.
- **`EINTR`.** A signal handler ran before any data moved. Try again.
- **`SIGPIPE`.** By default, sending on a connection the peer has closed ends the process silently. `MSG_NOSIGNAL` turns that into an ordinary `EPIPE` error.

On a blocking socket `send` usually takes everything, which is why the first bug survives testing. A signal at the wrong moment is enough to expose it. On a non-blocking socket, partial sends are normal.

`send_all` returning `true` means that the kernel has the bytes. It doesn't mean the peer has received them, let alone acted on them. Only a reply in your own protocol can tell you that.
