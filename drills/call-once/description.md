## Task

Write `Once`, which runs an initialiser exactly once however many threads ask for it. Use **double-checked locking**: an atomic flag for the common case, and a mutex for the first call.

```cpp
class Once {
public:
    template <class F>
    void call(F&& f);
};
```

## Requirements

- The first thread to arrive runs `f`. Others that arrive meanwhile wait for it to finish.
- When `call` returns, the initialiser has finished, and everything it wrote is visible to the caller.
- If `f` throws, the exception goes to that caller and the call doesn't count. The next `call` tries again.
- Once the work is done, `call` only **loads** an atomic. It doesn't touch the mutex. The tests can't check this, so check it yourself.
- Name the memory order of each atomic operation. Don't use `seq_cst` or `std::call_once`.

`f` doesn't use the same `Once`.

## Example

```cpp
Once once;
Config config;
// From any number of threads:
once.call([&] { config = load_config(); });
use(config);
```
