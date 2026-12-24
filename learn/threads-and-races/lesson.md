A trading system runs many things at once: one thread reads the network, another prices, another writes logs. Threads in one process share memory, which makes them fast to connect and easy to get wrong. This lesson covers starting threads and the bugs that come from sharing. Everything else in this track builds on it.

## Starting and joining

A **thread** is an independent sequence of instructions with its own stack and registers. All the threads in a process share the heap and the global variables.

```cpp
#include <iostream>
#include <thread>

int main() {
    int answer = 0;
    std::thread worker([&] { answer = 6 * 7; });
    worker.join();                 // waits for it to finish
    std::cout << answer << "\n";   // 42
}
```

`join` does two jobs. It waits, and it makes everything the thread wrote visible to the caller. Reading `answer` before `join` would be a bug.

Three rules cover most of `std::thread`:

- **Join it or detach it** before it's destroyed. Otherwise the program calls `std::terminate`. `std::jthread` (C++20) joins by itself, so prefer it. It can also ask the thread to stop.
- **Arguments are copied.** Use `std::ref`, or a lambda that captures by reference, when you want to share. Then make sure that the object outlives the thread.
- **An exception that leaves the thread's function ends the program.** Catch it inside, or use a future, below.

Starting a thread costs tens of microseconds on typical Linux servers, and more in a virtual machine. So systems start their threads once, at the beginning, and keep them.

## Data races

Two threads each add one to a counter a million times:

```cpp
int count = 0;
auto work = [&] { for (int i = 0; i < 1'000'000; ++i) ++count; };
```

The total is usually well below two million. `++count` is three steps: load, add, store.

```
thread A: load 5
thread B:          load 5
thread A: store 6
thread B:          store 6      <- one update is lost
```

The C++ standard defines the general case precisely. There's a **data race** when:

1. two threads access the same memory location,
2. at least one of them writes,
3. at least one of the accesses isn't atomic, and
4. nothing orders one before the other (neither **happens before** the other).

A data race is **undefined behaviour**. It isn't just "you may read an old value". The compiler assumes that races don't happen, and optimises on that basis. For example, it may load a plain `bool stop` once before a loop and never look again, so the loop runs for ever.

Two reads never race. Neither do writes to two different objects, such as two elements of a vector. (`std::vector<bool>` is the exception, because it packs elements into shared bytes.)

## Race conditions

A **race condition** is a wider idea: the result depends on timing in a way that you didn't intend. You can have one without any data race:

```cpp
if (inventory.available("AAPL") >= qty)   // locks, reads, unlocks
    inventory.remove("AAPL", qty);        // locks, writes, unlocks
```

Each call is safe. Together they aren't, because another thread can take the shares between the check and the action. This pattern is called **check-then-act**. The fix is to make both steps one operation, under one lock.

| | Data race | Race condition |
|---|---|---|
| What it is | Unordered access to memory | A logic error that depends on timing |
| In C++ | Undefined behaviour | Defined, but wrong |
| ThreadSanitizer finds it | Yes, if the code runs | No |

## Four ways to be safe

Consider them in this order:

1. **Don't share.** Give each thread its own data and combine the results after `join`. It's the fastest and the simplest.
2. **Share, but don't change.** Any number of threads can read data that nobody writes.
3. **Use a lock.** This works for any amount of data. See [Mutexes and condition variables](/learn/mutexes-and-condition-variables).
4. **Use atomics.** These suit single words such as counters, flags and indices. See [Atomics and memory ordering](/learn/atomics-and-ordering).

## Futures

A **future** is a one-time channel for a result. The thread that does the work holds the other end, a **promise**.

```cpp
std::promise<double> p;
std::future<double> f = p.get_future();
std::thread t([&] { p.set_value(price_book()); });   // or p.set_exception(...)
double px = f.get();    // waits, then returns the value or rethrows the exception
t.join();
```

`std::async(std::launch::async, fn)` does all of this in one line. Two surprises are worth knowing. The future that `std::async` returns **waits in its destructor**, so ignoring the result makes the call run synchronously. And `get` works only once: use `std::shared_future` for several readers.

## Finding races

Compile with `-fsanitize=thread` and run your tests. **ThreadSanitizer** (TSan) tracks which accesses are ordered, and reports the ones that aren't, even if the result happened to be right. Expect the program to run roughly 5 to 15 times slower. It only sees the code that runs, so the tests must exercise the threads. Every thread test on this site runs under it.

## Common mistakes

- **Using `volatile` to share data.** It gives neither atomicity nor ordering between threads.
- **Locking writers but not readers.** A read that overlaps a write is a data race too.
- **Capturing a loop variable by reference** in the thread's lambda. The loop changes it while the thread reads it.
- **Testing with a sleep.** `sleep_for` makes a bug rarer. It doesn't create any ordering.
- **"It's only an `int`, so it can't be torn."** On x86-64 the hardware may agree, but the compiler doesn't have to.

## In an interview

You may be asked for the difference between a data race and a race condition. Give both definitions, then the check-then-act example. When you're shown code, go through the shared variables one by one and ask who writes each, who reads it, and what orders them.

A good sentence is: "A data race is unsynchronised access to the same location with at least one write, and in C++ it's undefined behaviour. A race condition is a logic bug that depends on timing, and it can exist even if every access is locked."
