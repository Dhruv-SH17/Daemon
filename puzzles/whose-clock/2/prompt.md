That worked, so now they want it for the **whole network**. There are a lot of machines, and most of them have never sent each other a message. People will still ask about any two of them.

The interface is the same, but `machines` can now be more than 2.

```cpp
Clocks clocks(3, {{0, 1, 100, 130}, {1, 0, 200, 190},    // between 0 and 1
                  {1, 2, 300, 305}, {2, 1, 400, 402}});  // between 1 and 2
clocks.gap(0, 1);   // 10 to 30, as before
clocks.gap(0, 2);   // 8 to 35
```

I'd also like to know if the logs contradict each other. Think about what that means with more than two machines, and ask me about sizes.
