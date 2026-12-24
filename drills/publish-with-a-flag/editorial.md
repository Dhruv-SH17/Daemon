Write the message first, then set the flag with a release store. The consumer checks the flag with an acquire load, and only touches the message once it has read `true`.

`received_` doesn't need to be atomic, because only the consumer thread uses it. Spotting state that belongs to one thread is a large part of writing fast concurrent code.

**Say it aloud:** "The release store in `send` synchronises with the acquire load in `try_receive`, so the write to the message happens before the read."
