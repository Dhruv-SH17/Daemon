Someone keeps opening the cathedral doors. **The draught changes how fast every candle burns.** With the doors open they might burn three times as fast. Sometimes the air goes so still that they hardly burn at all, and we call that zero.

It can change at any time, and as often as people walk in and out:

```cpp
void draught(std::int64_t rate);
```

The `seconds` given to `light` now means how long the candle would last in normal air.

I'd also like to know when to come back:

```cpp
std::optional<std::int64_t> next_out() const;
```

It says how many seconds from now the next candle will be out, if the air stays as it is.

```cpp
Candles cathedral;
cathedral.light(1, 10);
cathedral.draught(3);
cathedral.next_out();    // 4
cathedral.advance(3);    // {}
cathedral.draught(1);
cathedral.next_out();    // 1
cathedral.advance(1);    // {1}
```
