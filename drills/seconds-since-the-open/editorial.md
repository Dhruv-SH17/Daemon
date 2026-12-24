Convert to New York time, and drop the zone, which leaves the time on the wall clock. `normalize` gives midnight of the local date, and adding 9 hours 30 minutes gives the open.

- **A fixed offset** of 5 hours is right in winter only. `tz_convert` knows the rules for each date.
- **Order matters.** Calling `normalize` before converting gives midnight in UTC, so an evening trade gets the wrong date.
- **Don't divide integers by 1e9.** `astype("int64")` counts in whatever unit the column has. In pandas 3 that's often microseconds, and the result is 1,000 times too small. `total_seconds` always gives seconds.

With the zone kept, midnight plus 9.5 hours would be 10:30 on the day when clocks go forward, because adding a `Timedelta` counts hours that really passed. On the wall clock, the sum is simple. That's safe here because the clocks change at 02:00, outside the times allowed.

Say it aloud: "Store UTC, convert to the exchange's zone for anything about the trading day, and never assume the unit."
