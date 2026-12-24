The feed now brings **ten times the trades**, on four threads, and a profile shows them queuing for your lock. Yet almost none of them set anything off: the price hasn't reached any alert.

- A trade that sets off nothing must not wait for other trades. With four threads making only such trades, it should be at least 3 times faster than taking a lock for each one.
- That has to hold after alerts near the price have fired or been cancelled.
- If `add` returned before `on_price` began, even on another thread, the trade must take that alert into account.
- `add`, `cancel` and trades that do fire can still take a lock.

The interface and every guarantee from before stay the same.
