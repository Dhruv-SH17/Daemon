## Task

Nobody knows why `legacy_fee` does what it does, but clients are billed with it. Before anyone tidies it, write **characterisation tests**: tests that pin down what it does now, odd parts included.

Several rewrites are waiting. Two behave exactly like the original, and six don't.

```cpp
int legacy_fee(int qty, int price, char venue, bool maker);  // given, in the starter

// fee(qty, price, venue, maker) calls the rewrite being tested.
void check_fee(auto fee, auto& expect);
```

You can call `legacy_fee` from your checks.

## How your checks report

- Call `expect(condition, "what you checked")`. If the condition is false, the rewrite is rejected. The text is shown if you reject a correct one.
- `expect` doesn't stop the function, so later checks still run.
- An exception that escapes from your function also rejects the rewrite.

## Requirements

- Accept a rewrite that matches `legacy_fee` for every `qty` from -10,000 to 10,000, `price` from 0 to 10,000, and any `venue`. Don't test outside that range.
- Don't change `legacy_fee`. Where it looks like a mistake, the mistake is the behaviour to keep.
- Finish within a second or so. There are too many inputs to try them all.

## Example

```cpp
expect(fee(100, 50, 'N', false) == legacy_fee(100, 50, 'N', false), "100 at 50 on N");
```
