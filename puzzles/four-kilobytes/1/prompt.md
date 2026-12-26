We're writing software for a small device. It has no `malloc`. You get one buffer of 4,096 bytes, and the rest of the program comes to you when it needs some memory.

```cpp
class Memory {
public:
    void* allocate(std::size_t size);
};
```

```cpp
Memory memory;
void* a = memory.allocate(100);
void* b = memory.allocate(20);    // somewhere else: the two never share a byte
```

Nobody gives anything back yet. I've left a few things out, so ask about whatever you'd want to know before writing it.
