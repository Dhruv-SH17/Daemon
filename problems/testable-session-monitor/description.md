## Prerequisites

- Passing in a clock, and what a fake is: [Test doubles and properties](/learn/test-doubles-and-properties)
- Virtual functions and references
- Optional warm-up: the drill [Inject the Clock](/drills/inject-the-clock)

## Task

Both ends of a trading session send a **heartbeat** when they have nothing else to say. If the other side goes quiet, you send a **test request**, and if there's still no answer, you disconnect.

A colleague wrote this with `sleep_for` in a thread and a real socket. Its one test takes 90 seconds and fails twice a week. Redesign it so that the clock and the connection are passed in, and nothing sleeps: the caller's event loop calls `poll`, and asks when to call it next.

```cpp
using Time = std::chrono::milliseconds;  // since some fixed moment

struct Clock {
    virtual ~Clock() = default;
    virtual Time now() const = 0;
};
struct Link {
    virtual ~Link() = default;
    virtual void send_heartbeat() = 0;
    virtual void send_test_request() = 0;
    virtual void disconnect() = 0;
};

class SessionMonitor {
public:
    SessionMonitor(const Clock& clock, Link& link, Time interval);
    void on_sent();      // the application has just sent a message
    void on_received();  // any message has just arrived
    void poll();         // does whatever is due
    bool connected() const;
    std::optional<Time> next_deadline() const;
};
```

## Requirements

Let `patience` be `interval + interval / 5`. When the monitor is created, count a message as both sent and received at that moment.

`poll` does **at most one** of these, the first that applies:

1. **Disconnect**, if a test request has gone unanswered for `patience` or longer.
2. **Send a test request**, if none is waiting for an answer, and nothing has been received for `patience` or longer.
3. **Send a heartbeat**, if nothing has been sent for `interval` or longer.

And:

- Heartbeats and test requests that the monitor sends count as sent.
- Anything received answers a test request.
- The time for rule 1 starts when the test request was sent. So if `poll` is called very late, the other side still gets its chance to answer.
- After disconnecting, the session is over: `connected` is `false`, `next_deadline` is empty, and every other call does nothing.
- `next_deadline` is the earliest time at which `poll` would do something, if nothing is sent or received before then. It can be in the past, if `poll` is late.
- `poll` calls `now` exactly once, so that all its decisions use the same time. The constructor, `on_sent` and `on_received` can call it at most once each.

## Constraints

- `interval` is at least 5 ms. The clock never goes back.
- Everything happens on one thread. The link doesn't call the monitor back.
- The clock and the link outlive the monitor.
- Don't sleep, start threads, or read a real clock.

## Example

With an interval of 1,000 ms and a silent peer, starting at 0:

| Time | `poll` does | `next_deadline` afterwards |
|---|---|---|
| 999 | nothing | 1000 |
| 1000 | sends a heartbeat | 1200 |
| 1200 | sends a test request | 2200 |
| 2200 | sends a heartbeat | 2400 |
| 2400 | disconnects | none |

## Why this matters

FIX sessions work much like this, and most trading protocols have something similar. It's also a common design question: "how would you test code that depends on time?" The answer changes the design. Once the monitor is told the time and only says what should happen, it has no threads, no sleeps and no races, and a day of silence takes a microsecond to test.
