Some code is hard to test because of what it touches: a clock, a socket, an exchange that won't fail when you ask it to. Other code is hard because it has too many states to list by hand. This lesson has an answer for each. Replace what it touches with something that you control, and let the computer generate the cases.

## Injecting what you depend on

This function can't be tested well:

```cpp
bool market_open() {
    auto now = std::chrono::system_clock::now();  // whatever time the test happens to run
    // ...
}
```

It **reaches out** for the time. Hand it the time instead, and every minute of the day can be tested in a loop:

```cpp
bool market_open(int minute_of_day);
```

That's **dependency injection**: code is given what it needs, and doesn't fetch it. There are three common forms in C++:

| Form | Good for | Cost |
|---|---|---|
| Pass a value | Pure decisions, such as the one above | None. Prefer it |
| Pass an interface or `std::function` | Clocks, gateways, loggers | An indirect call, about 1 to 2 ns if it's predicted |
| Pass a type, `template <class Clock>` | Hot paths | None at run time, but the code moves to headers |

Time, randomness, files, the network and environment variables are the usual things to inject. Give production a default, such as `steady_clock::now`, so that ordinary callers don't have to care.

A test should almost never sleep. A sleep that's long enough on your laptop is too short on a busy build machine, and that makes the test **flaky**. With a clock that you set, an hour of silence takes microseconds.

## Fakes, stubs and mocks

Anything that stands in for the real thing is a **test double**. The names are often mixed up, so say what you mean:

- A **stub** gives fixed answers. `now()` always returns 9:30.
- A **fake** really works, but simply: a database held in a `std::map`, or a gateway that plays back a list of replies and records what it was sent.
- A **mock** is told in advance which calls to expect, and fails the test if they don't come.

With GoogleMock, a mock looks like this:

```cpp
struct MockGateway : Gateway {
    MOCK_METHOD(Reply, send, (int order_id), (override));
};

MockGateway gateway;
EXPECT_CALL(gateway, send(7)).Times(3).WillRepeatedly(Return(Reply::busy));
```

A fake with a record does the same job:

```cpp
FakeGateway gateway({busy, busy, busy});
sender.submit(7);
EXPECT_EQ(gateway.sent, (std::vector<int>{7, 7, 7}));
```

**Prefer a fake, and check the result.** A mock ties the test to exactly how the code talks to its neighbour. If you later replace two calls with one better call, every mock breaks, although nothing is wrong. Use a mock where the call itself is the result, such as "it sends exactly one cancel".

Don't replace everything. If five mocks surround ten lines of code, the test only shows that the code calls mocks. Plain data types and pure functions need no doubles at all.

Doubles also can't tell you that you've misunderstood the real exchange. Keep a few integration tests against its simulator.

## Property tests

A normal test says "for this input, the answer is 42". A **property test** says what must hold for **every** input, then tries hundreds of random ones. Useful kinds of property:

- **Round trip:** `decode(encode(x)) == x`.
- **Same as something simpler:** the fast version agrees with a slow, obvious one. This is a **model**, or an oracle.
- **Never changes:** the total quantity in a matching engine is conserved.
- **Doing it twice:** sorting a sorted list, or adding the same range again, changes nothing.
- **Order doesn't matter:** adding A then B gives the same set as B then A.

The model is the strongest, and the easiest to explain. This tests a sliding-window maximum:

```cpp
std::mt19937 rng(42);
for (int round = 0; round < 1000; ++round) {
    std::vector<int> v(rng() % 12);
    for (int& x : v) x = rng() % 5;
    std::size_t k = 1 + rng() % 4;
    assert(fast_max(v, k) == slow_max(v, k));
}
```

The details matter more than the number of rounds:

- **Use small inputs and few distinct values.** Values from 0 to 4 give many ties. Random 32-bit numbers almost never repeat, so bugs with ties stay hidden.
- **Start afresh often.** Many short runs reach more states than one long one.
- **Fix the seed,** or print it when a test fails, so that the failure happens again.
- **Test the limits separately.** Small inputs never overflow or fill a table.

## Shrinking

A random failure is often long and full of noise. **Shrinking** removes parts while it still fails, until nothing more can go. A list of 4,000 messages may come down to 3, and then the bug is usually obvious. Libraries such as RapidCheck for C++ and Hypothesis for Python do this for you. Keep the short case as an ordinary test.

## Fuzzing

A **fuzzer** feeds random bytes to code, and watches which branches each input reaches. It keeps the inputs that reach something new, and mutates those. So it can work its way deep into a parser that pure chance would never get through.

```cpp
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    parse_message(data, size);  // must not crash, whatever the bytes
    return 0;
}
```

With Clang, build it with `-fsanitize=fuzzer,address`. The sanitizer turns a silent out-of-bounds read into a failure. Fuzz anything that reads bytes from outside: feed parsers, FIX messages and config files.

## Common mistakes

- **Sleeping in a test**, or reading the real clock.
- **Mocking what you're testing**, so that nothing real runs.
- **Random inputs from a huge range**, which never collide.
- **A new seed each run that nobody prints.** The failure can't be repeated.
- **A model that copies the code.** It copies the bug too.

## In an interview

If your code touches time or the network, say how you'd test it before you're asked: "I'd pass in the clock, so a test can move time forward by hand." For a data structure: "I'd run random operations against a `std::map` with a fixed seed, using a small range of keys so that they collide." If someone asks about mocks: "I prefer a simple fake, and I check the outcome. I use a mock when the call is the outcome."
