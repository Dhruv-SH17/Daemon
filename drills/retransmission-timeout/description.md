## Task

TCP retransmits a segment if no acknowledgement arrives in time. Too short a timeout sends needless copies. Too long a timeout leaves the connection idle. So TCP measures round trips, and allows for how much they vary. Write that estimator, which follows RFC 6298.

```cpp
class RtoEstimator {
public:
    RtoEstimator(double min_rto_ms, double max_rto_ms);
    void on_ack(double rtt_ms, bool was_retransmitted);
    void on_timeout();
    double rto_ms() const;
};
```

## Requirements

Before any sample, the timeout is 1000 ms.

**`on_ack`** takes a round trip time `R`. If the segment had been retransmitted, ignore the call completely: there's no way to tell which copy was acknowledged.

- For the first sample: `srtt = R` and `rttvar = R / 2`.
- For later samples: `rttvar = 3/4 * rttvar + 1/4 * |srtt - R|`, using the old `srtt`. Then `srtt = 7/8 * srtt + 1/8 * R`.
- Then the timeout becomes `srtt + 4 * rttvar`.

**`on_timeout`** doubles the timeout. It stays doubled until a sample that isn't ignored recalculates it.

The timeout is always kept between `min_rto_ms` and `max_rto_ms`, including the initial value and after doubling.

## Example

```cpp
RtoEstimator e(1, 60000);
e.on_ack(100, false);   // srtt 100, rttvar 50:         rto 300
e.on_ack(100, false);   // srtt 100, rttvar 37.5:       rto 250
e.on_ack(180, false);   // srtt 110, rttvar 48.125:     rto 302.5
e.on_timeout();         // rto 605
```
