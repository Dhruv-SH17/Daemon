A smart pointer owns another object and destroys it at the right time. "Implement `shared_ptr`" is a common exercise, because one small class touches ownership, templates, atomics and memory layout. You should already know [move semantics](/learn/move-semantics).

## `unique_ptr`: one owner

It holds a pointer and deletes it in its destructor. It can be moved but not copied. It's 8 bytes on a 64-bit machine, and dereferencing costs the same as a raw pointer.

The deleter is part of the type. If it's a class with no data, it takes no space, thanks to the **empty base optimisation** or `[[no_unique_address]]`. A function pointer as the deleter doubles the size to 16 bytes.

## `shared_ptr`: a counted owner

A `std::shared_ptr` is two pointers: one to the object, and one to a **control block** on the heap.

```
shared_ptr:  [ object ptr | control ptr ]
                               │
                               ▼
             [ strong count | weak count | deleter ]
```

- **Strong count reaches 0:** the object is destroyed.
- **No strong or weak owners left:** the control block is freed.

The deleter lives in the control block, so it isn't part of the type. That's also why `std::shared_ptr<Base>(new Derived)` destroys a `Derived` correctly even without a virtual destructor. `std::unique_ptr<Base>` doesn't.

## `make_shared`

`std::shared_ptr<Order>(new Order)` allocates twice. `std::make_shared<Order>()` puts the object and control block in **one block**, which is one allocation and better locality.

The catch: while any `weak_ptr` exists, the object's memory stays allocated, even though its destructor has run. `make_shared` also can't take a custom deleter.

## Threads

The **counts are atomic**, so threads can copy and destroy their own `shared_ptr`s to one object. The object itself isn't protected. Nor is a single `shared_ptr` variable that one thread writes while another uses it.

| Operation | Order | Why |
|---|---|---|
| Increment | `relaxed` | You already hold a reference, so the object can't go away |
| Decrement | `acq_rel` | Whoever destroys the object must see every owner's writes |

[Atomics and memory ordering](/learn/atomics-and-ordering) explains these terms.

Each atomic operation costs roughly 20 cycles on x86-64 when the cache line is already yours, and far more when several cores fight over it. So on a hot path, pass `const T&` if the function only uses the object. Take a `shared_ptr` by value only to keep a share.

## `weak_ptr`

If A owns B and B owns A, neither count reaches zero and both leak. Make one direction a `std::weak_ptr`, which watches the object without keeping it alive.

`lock()` returns a `shared_ptr`, empty if the object is gone. It must check and increment **in one atomic step**. An implementation uses a compare-and-swap loop that adds one only if the strong count isn't zero. A plain `fetch_add` could bring a dying object back.

## Intrusive counts

If the count is stored inside the object, there's no control block. The pointer is 8 bytes, and wrapping a raw pointer again is safe. The price is that the type must support it.

## Common mistakes

- **Two `shared_ptr`s made from one raw pointer.** That's two control blocks, and a double delete. `std::shared_ptr<T>(this)` is the same bug: use `std::enable_shared_from_this`.
- **Calling `expired()` and then `lock()`.** The answer can change in between. Call `lock()` and test the result.
- **Using `shared_ptr` by default.** Start with `unique_ptr`, and share only when you can't name one owner.

## In an interview

Draw the control block first, then write the code. State the two rules about the counts, and justify each memory order.

Worth saying: "The increment can be relaxed because I already own a reference. The decrement is acquire-release, so that whoever destroys the object sees every other owner's writes."
