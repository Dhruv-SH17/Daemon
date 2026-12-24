## Prerequisites

**What you should already know**

- How a doubly linked list works
- Inheritance, and `static_cast` between a base and a derived class
- What an iterator has to provide

**What to study first**

- [Intrusive and non-intrusive containers](https://www.boost.org/doc/libs/release/doc/html/intrusive/intrusive_vs_nontrusive.html), in the Boost documentation
- [`std::bidirectional_iterator`](https://en.cppreference.com/w/cpp/iterator/bidirectional_iterator)
- In Daemon: problem 12, Fixed-Capacity Object Pool

## Task

In an intrusive list, the links are members of the elements themselves. The list never allocates and never owns anything. Write the hook that an element inherits from, and the list.

```cpp
struct Order : ListHook<> { int id; };

template <class Tag = void>
class ListHook {
public:
    ListHook() noexcept;
    ListHook(const ListHook&) noexcept;
    ListHook& operator=(const ListHook&) noexcept;
    ~ListHook();                          // unlinks
    bool is_linked() const noexcept;
    void unlink() noexcept;               // does nothing if not linked
};

template <class T, class Tag = void>      // T inherits publicly from ListHook<Tag>
class IntrusiveList {
public:
    using iterator = /* a bidirectional iterator over T& */;

    IntrusiveList() noexcept;
    ~IntrusiveList();                     // unlinks every element
    // not copyable or movable

    void push_back(T& x) noexcept;        // precondition: x isn't linked through this hook
    void push_front(T& x) noexcept;
    iterator insert(iterator before, T& x) noexcept;   // returns an iterator to x
    iterator erase(iterator it) noexcept;              // unlinks it, and returns the next position
    void pop_front() noexcept;            // precondition: not empty
    void splice_back(IntrusiveList& other) noexcept;   // moves all of other's elements to the end
    void clear() noexcept;                // unlinks every element

    T& front() noexcept;                  // precondition: not empty
    T& back() noexcept;
    bool empty() const noexcept;
    std::size_t count() const noexcept;   // walks the list
    iterator begin() noexcept;
    iterator end() noexcept;
    static iterator iterator_to(T& x) noexcept;        // precondition: x is linked
};
```

## Requirements

**The hook**

- `unlink()` takes the element out of whatever list it's in, in O(1), without being told which. An element that's destroyed unlinks itself.
- Copying an element doesn't copy its membership. A copy starts unlinked. Assigning to an element leaves its own links as they are.
- `sizeof(ListHook<>)` is at most two pointers.

**The list**

- Everything is O(1), except `clear`, `count` and the destructor. That includes `splice_back`, whatever the length. Afterwards, `other` is empty and usable.
- `splice_back` with the list itself changes nothing.
- An element that leaves a list, in any way, has `is_linked() == false` and can join another.
- Removing one element doesn't invalidate iterators to the others. `end()` stays valid too.
- Nothing allocates.

**Tags** let one object be in several lists at once. An element that inherits from both `ListHook<ByPrice>` and `ListHook<ByClient>` can be in an `IntrusiveList<T, ByPrice>` and an `IntrusiveList<T, ByClient>`, independently.

## Constraints

- `T` inherits from `ListHook<Tag>` exactly once, and not virtually.
- Single-threaded.
- An element stays at the same address while it's linked.

## Example

```cpp
Order a{{}, 1}, b{{}, 2}, c{{}, 3};
IntrusiveList<Order> level;
level.push_back(a);
level.push_back(b);
level.push_back(c);
b.unlink();              // no search, no list needed
for (Order& o : level) { /* 1, then 3 */ }
```

## Why this matters

An order book needs to cancel an order in the middle of a queue in O(1), given only the order. With `std::list<Order>`, you'd have to store an iterator somewhere, and every add would allocate a node. With an intrusive list, the order **is** the node. It comes from a pool, and it can sit in a price level and in its client's list at the same time.

The Linux kernel uses this design nearly everywhere (`struct list_head`), so the question also shows whether you've met systems code.
