It has been running for weeks, and now we get failures that nobody can explain. The log says there were 1,500 bytes free, and a request for 500 was refused. They were free, but in little pieces, with blocks still in use between them.

I need that request to work. You can change the interface. I talked to the people who use it, and they could live with this:

```cpp
class Memory {
public:
    using Handle = std::uint64_t;

    Handle allocate(std::size_t size);   // 0 if there's no room
    void* get(Handle h);                 // where the block is
    bool release(Handle h);              // was it a block that's still held?
};
```

```cpp
Memory::Handle h = memory.allocate(sizeof(int));
*static_cast<int*>(memory.get(h)) = 42;
// ... later, after other people have used it too ...
int x = *static_cast<int*>(memory.get(h));    // still 42
memory.release(h);
memory.get(h);                                // nullptr
```

They've agreed to ask for the address each time, and not to keep it for long. Ask me what "long" means, among other things.
