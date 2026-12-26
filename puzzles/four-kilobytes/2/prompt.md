That worked, until the device had been on for a minute and the memory was all gone. People need to be able to give it back.

```cpp
void release(void* p);
```

They'll hand you the address that you gave them. They won't tell you how big it was.

```cpp
void* a = memory.allocate(2000);
void* b = memory.allocate(1900);
memory.release(a);
memory.release(b);
memory.allocate(4000);            // must work: it's all free again
```

It has to keep running for months, so think about what the buffer looks like after a lot of this.
