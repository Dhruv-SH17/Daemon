This is **state-machine replication**: the same start, the same inputs in the same order, and deterministic processing give the same state. The replica's job is to turn a messy stream back into the exact sequence.

An ordered map of early messages keeps both questions simple. Is the next one here? And where does the first gap end? Each message is inserted and removed once, so it's O(log n) for each.

A machine that starts late needs no special case. Its first message shows a gap from 1, and a replay fills it. For long histories, load a **snapshot** and replay from there.

Determinism is the hard part in practice. The state can't depend on the local clock, thread timing, random numbers, or the order of a hash map keyed by address. When an exchange needs the time, the sequencer puts it in the message.

**Say it aloud:** "I'd put the timestamp in the sequenced message, so that every replica sees the same time."
