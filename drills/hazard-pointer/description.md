## Task

One writer replaces a shared object, and several readers use it without locks. The writer must delete old objects, but not while a reader is still using one. Solve it with **hazard pointers**: each reader has a slot where it announces the object it's using.

```cpp
template <class T>
class HazardCell {
public:
    HazardCell(std::unique_ptr<T> initial, std::size_t readers);
    ~HazardCell();                          // frees everything

    const T& acquire(std::size_t reader);   // valid until release(reader)
    void release(std::size_t reader);

    void update(std::unique_ptr<T> next);   // the single writer thread only
    std::size_t retired() const;            // writer only: replaced, but not freed yet
};
```

## Requirements

- `acquire` returns the current object. It stays alive until that reader calls `release`, however many updates happen meanwhile.
- `update` publishes `next` and retires the old object. Before it returns, it **frees every retired object that no reader is using**, including older ones.
- `update` never waits for a reader.
- No locks, `shared_ptr` or fences.

Readers are numbered from 0 to `readers - 1`, and each number is used by one thread. Each reader holds one object at a time. No thread is using the cell when it's destroyed.

## Example

```cpp
HazardCell<Config> cell(std::make_unique<Config>(1), 2);
const Config& c = cell.acquire(0);         // config 1
cell.update(std::make_unique<Config>(2));  // config 1 is in use, so it's kept
cell.retired();                            // 1
cell.release(0);
cell.update(std::make_unique<Config>(3));  // frees configs 1 and 2
cell.retired();                            // 0
```
