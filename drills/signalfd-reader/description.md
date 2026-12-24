## Task

Receive signals as data, with no handler.

```cpp
struct Received {
    int signal;
    int sender;   // process id
};

class SignalReader {
public:
    explicit SignalReader(std::initializer_list<int> signals);  // throws std::system_error
    ~SignalReader();
    SignalReader(const SignalReader&) = delete;
    SignalReader& operator=(const SignalReader&) = delete;

    int fd() const;                  // readable when a signal is waiting
    std::optional<Received> next();  // never blocks
};
```

## Requirements

- While the reader exists, the listed signals don't have their usual effect. `next` returns one waiting signal, or nothing if there is none.
- Signals that aren't listed behave as before.
- The descriptor isn't inherited by programs that the process executes.
- The destructor throws away any listed signals that are still waiting, then restores the signal mask that the thread had before.
- The program has one thread, and at most one reader.

## Example

```cpp
SignalReader r({SIGTERM, SIGHUP});
kill(getpid(), SIGHUP);
// poll(r.fd()) now reports POLLIN
r.next();   // {SIGHUP, getpid()}
r.next();   // nothing
```
