## Task

An x86-64 core doesn't write a store straight to the cache. It puts it in a private **store buffer**, and other cores see it only when it drains. Model one core, so that the famous `r1 == 0 && r2 == 0` result can be reproduced without threads.

```cpp
using Memory = std::map<char, int>;   // shared by all cores; a missing variable is 0

class Core {
public:
    explicit Core(Memory& shared);
    void store(char var, int value);    // into this core's buffer only
    int  load(char var) const;
    bool drain_one();                   // false if the buffer is empty
    void fence();                       // like mfence
    int  exchange(char var, int value); // like xchg: returns the old value
};
```

## Requirements

- `store` adds to the end of the buffer. Shared memory doesn't change.
- `load` returns this core's **newest** buffered value for `var`, if it has one. Otherwise it reads shared memory. It drains nothing, and doesn't add to the map.
- `drain_one` writes the **oldest** buffered store to shared memory and removes it.
- `fence` drains the whole buffer, in order.
- `exchange` drains the buffer, then reads and writes shared memory directly.

The model is single-threaded. The buffer has no size limit.

## Example

```cpp
Memory mem;
Core c1(mem), c2(mem);
c1.store('x', 1);
c2.store('y', 1);
c1.load('y');    // 0: c2's store is still in its buffer
c2.load('x');    // 0: both cores read 0
c1.load('x');    // 1: a core sees its own stores
c1.fence();
c2.load('x');    // 1
```
