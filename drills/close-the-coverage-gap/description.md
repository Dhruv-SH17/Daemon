## Task

`in_session` says whether a market is open. Times are minutes after midnight, from 0 to 1439:

- The session includes the minute `open`, but not the minute `close`.
- If `open` is later than `close`, the session runs through midnight. For futures, 18:00 to 17:00 is common.
- If `open` equals `close`, the market is closed all day.

The checks in the starter run every line of a normal version, so a coverage report says 100%. They still accept five broken versions. Extend them until they catch all five, without rejecting a correct one.

```cpp
// in_session(minute, open, close) calls the version being tested.
void check_session(auto in_session, auto& expect);
```

## How your checks report

- Call `expect(condition, "what you checked")`. If the condition is false, the version is rejected. The text is shown if you reject a correct version.
- `expect` doesn't stop the function, so later checks still run.
- An exception that escapes from your function also rejects the version.

## Requirements

- All three arguments are `int`, from 0 to 1439. Don't test other values, because the rule doesn't cover them.

## Example

```cpp
expect(in_session(600, 570, 960), "10:00 is in a session from 9:30 to 16:00");
```
