That worked, so now I look after the candles in a cathedral. There are hundreds of thousands of them, and I only look in now and then. It might be a second since my last visit, or it might be **a trillion**.

So `tick` goes, and this replaces it:

```cpp
std::vector<std::uint64_t> advance(std::int64_t seconds);
```

It returns every candle that has gone out since the last call. `light` and `burning` stay as they are.

```cpp
Candles cathedral;
cathedral.light(1, 1'000'000'000'000);
cathedral.light(2, 5);
cathedral.light(3, 2);
cathedral.advance(10);                // {3, 2}
cathedral.advance(999'999'999'989);   // {}
cathedral.advance(1);                 // {1}
```

Most visits find that nothing has gone out, and those have to be quick.
