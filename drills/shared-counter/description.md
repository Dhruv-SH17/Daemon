## Task

Write a counter that several processes can add to at the same time. It's created before the processes are forked.

```cpp
class SharedCounter {
public:
    SharedCounter();   // starts at 0
    ~SharedCounter();
    SharedCounter(const SharedCounter&) = delete;
    SharedCounter& operator=(const SharedCounter&) = delete;

    void add(std::uint64_t n);
    std::uint64_t value() const;
};
```

## Requirements

- After a `fork`, parent and child use the same counter. No update is lost, however many processes add at once.
- Don't create any file or named object. The memory goes away with the processes.
- The destructor unmaps the memory in the process that runs it. Other processes can go on using theirs.
- Throw `std::bad_alloc` if the memory can't be mapped.

## Example

```cpp
SharedCounter c;
if (fork() == 0) { c.add(5); _exit(0); }
wait(nullptr);
c.value();   // 5
```
