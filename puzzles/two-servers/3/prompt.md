Yesterday a network fault made each server miss a few dozen trades, and not the same ones. Your summary said "I can't tell", which was honest, but no help.

So now I want **the whole list**: what's missing on each side, up to about 50 trades. You can have more room, a few kilobytes. But there are still millions of trades, so sending them all is still out.

The interface stays the same. For example, if `a` has 101, 102, 103 and 104, and `b` has 101, 104 and 105:

```cpp
a.differences(b);   // only_here {102, 103}, only_there {105}
```

If there's too much to work out, say so. A wrong list would be worse than none.

I've been loose about the numbers, so pin me down.
