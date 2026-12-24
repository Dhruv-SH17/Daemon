## Task

A TCP sender may have at most `cwnd` bytes sent but not yet acknowledged. Write the classic Reno rules for changing `cwnd`.

```cpp
enum class Action { none, fast_retransmit };

class Reno {
public:
    Reno(std::uint32_t mss, std::uint32_t cwnd, std::uint32_t ssthresh);

    void on_ack(std::uint32_t bytes_acked);                  // new data was acknowledged
    Action on_duplicate_ack(std::uint32_t bytes_in_flight);  // the same number again
    void on_timeout(std::uint32_t bytes_in_flight);

    std::uint32_t cwnd() const;
    std::uint32_t ssthresh() const;
    bool in_recovery() const;
};
```

`mss` is the largest segment size. All sizes are in bytes.

## Requirements

**`on_ack`**, outside recovery:

- If `cwnd < ssthresh` (slow start), add `min(bytes_acked, mss)` to `cwnd`.
- Otherwise (congestion avoidance), add `bytes_acked` to a counter. If the counter is now at least `cwnd`, subtract `cwnd` from the counter, then add `mss` to `cwnd`. This happens at most once per call.

In recovery, `on_ack` only ends the recovery: `cwnd = ssthresh`, and the counter goes back to 0.

Either way, it resets the count of duplicates.

**`on_duplicate_ack`**, outside recovery: count it. On the third in a row, set `ssthresh = max(bytes_in_flight / 2, 2 * mss)` and `cwnd = ssthresh + 3 * mss`, enter recovery and return `fast_retransmit`. In recovery, each call adds `mss` to `cwnd`. All other calls return `none`.

**`on_timeout`**: set `ssthresh` as above and `cwnd = mss`. Leave recovery, and reset the duplicate count and the counter.

## Example

```cpp
Reno r(1000, 2000, 4000);
r.on_ack(1000);              // 3000, slow start
r.on_ack(1000);              // 4000, now at ssthresh
for (int i = 0; i < 4; ++i) r.on_ack(1000);
r.cwnd();                    // 5000: one more segment after a full window
r.on_duplicate_ack(5000);    // none
r.on_duplicate_ack(5000);    // none
r.on_duplicate_ack(5000);    // fast_retransmit: ssthresh 2500, cwnd 5500
r.on_ack(5000);              // recovered: cwnd 2500
```
