## Task

Model the memory of a group of processes that share pages after a fork. Each page holds one `int`. A **frame** is a piece of physical memory that holds one page.

```cpp
class CowMemory {
public:
    explicit CowMemory(int pages);        // pages per process
    int create();                         // a new process with untouched pages
    int fork(int pid);                    // a child that shares all of pid's pages
    void exit(int pid);
    int read(int pid, int page) const;
    void write(int pid, int page, int value);
    int frames() const;                   // frames in use now
    int copies() const;                   // copies made so far
};
```

## Requirements

- Process ids are 1, 2, 3 and so on, in order of creation by either `create` or `fork`. They're never reused. Every call gets a live process and a valid page.
- A page that was never written reads as 0 and uses no frame. The first write to it takes a frame, and isn't a copy.
- `fork` takes no frames and makes no copies. Parent and child then see the same values.
- A write to a frame that more than one process uses first copies it, so that only the writer sees the change. A write to a frame that **one** process uses happens in place.
- A frame is free as soon as nobody uses it.

## Example

```cpp
CowMemory m(4);
int a = m.create();     // 1
m.write(a, 0, 10);      // frames 1, copies 0
int b = m.fork(a);      // 2, still 1 frame
m.write(b, 0, 20);      // frames 2, copies 1
m.read(a, 0);           // 10
m.write(a, 0, 11);      // in place: a is the only user now. Still 1 copy
```
