# Trading system

A small low-latency trading system in C++20. It reads two lossy lines of binary market data, rebuilds the order books, decides where to quote, and sends orders through hard risk limits. It trades against a simulated exchange, which is included.

```
packets -> feed handler -> order books -> strategy -> order manager and risk -> exchange
                                             ^                 |
                                             +---- fills ------+
```

| File | What it does | Source |
|---|---|---|
<!--parts-->
| `include/types.hpp` | The types that every part shares | Given |
| `include/exchange.hpp` | The simulated market and exchange | Given |

## Build and run

It needs Linux on x86-64 (WSL works), CMake 3.20 and g++ 13 or newer.

```
cmake -B build && cmake --build build -j
./build/replay                 # trade, then measure latency
./build/replay 500000 2000 7   # packets, nanoseconds between them, seed
```

Latency is measured from the moment that each packet was due to when the system has finished reacting to it. It includes waiting in the queue, so one slow packet also counts against those behind it. The figures depend on the machine, and on what else is running.

## Tests

```
ctest --test-dir build --output-on-failure
cmake -B build-asan -DSANITIZE=address,undefined && cmake --build build-asan -j && ctest --test-dir build-asan --output-on-failure
cmake -B build-tsan -DSANITIZE=thread && cmake --build build-tsan -j && ctest --test-dir build-tsan --output-on-failure
```

## Limits

- The market is random and my orders don't appear in its data, so profit here says nothing about real trading.
- Lost packets aren't requested again. A book with a gap isn't traded until the exchange next refreshes it.
- Each instrument has at most one order on each side.
