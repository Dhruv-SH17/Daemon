The network team loves it, and wants it on a **live screen**. Messages now arrive one at a time, all day, and the screen asks for a range after each one. Working everything out again for every message is far too slow.

There's also the odd corrupt message. If one contradicts what we've already accepted, refuse it, and carry on as if it had never come.

```cpp
bool add(const Message& m);   // false if it was refused
```

The rest of the interface stays. For example:

```cpp
Clocks clocks(3, {});
clocks.add({0, 1, 100, 130});   // true
clocks.add({1, 2, 300, 305});   // true
clocks.gap(0, 2);               // no lowest, highest 35
clocks.add({2, 0, 400, 380});   // true
clocks.gap(0, 2);               // 20 to 35
clocks.add({0, 2, 500, 519});   // false
clocks.gap(0, 2);               // still 20 to 35
```

Tell me what "too slow" would mean to you, then ask me.
