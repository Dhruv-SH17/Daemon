These are two moving averages: one of the round trip, and one of how far samples stray from it. Allowing four times the variation means a steady path gets a tight timeout and a jittery one gets slack.

Two rules carry names. **Karn's rule** says not to measure retransmitted segments. **Exponential backoff** says to double the timeout each time it fires, so that a congested network gets relief.

The minimum matters most in a data centre. Linux uses 200 ms by default, against round trips of perhaps 50 µs. One loss that needs a timeout therefore costs thousands of round trips. That's why fast retransmit, which needs no timer, is so valuable, and why the last segment of a burst is the worst one to lose: nothing follows it to trigger duplicate acknowledgements. Linux also sends a **tail loss probe** after about two round trips to help with this case.

RFC 6298 itself suggests a 1 second minimum. Real systems go lower.
