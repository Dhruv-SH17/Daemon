## Approach

The list is a ring that includes a sentinel hook inside the list object. An empty list is the sentinel pointing at itself. Every element therefore always has two real neighbours, and `insert_before` and `unlink` have no branches for the ends.

`unlink` needs nothing but the element. If it's first, its neighbour is the sentinel, and updating the sentinel updates `begin()`. A list with separate `head` and `tail` pointers would need to know which list to fix.

## The hook's special members

| Operation | What the default does | What you want |
|---|---|---|
| Copy constructor | Copies the links, so the copy thinks it's in the list | Start unlinked |
| Copy assignment | Overwrites the links, which corrupts the ring | Leave the links alone |
| Destructor | Nothing, so the neighbours point at a dead object | Unlink |

This is the part that candidates forget. With the defaults, `Order copy = a;` compiles and looks harmless. Then the copy is destroyed.

## Splice

Four pointers change, whatever the length. The other sentinel must then point to itself again, or both lists would claim the same elements.

That's also why there's no O(1) `size()`. A stored size would need updating in `unlink`, which doesn't know the list. You can have a cheap size or an unlink that needs no list, but not both.

## Complexity

Everything is O(1) except `clear`, `count` and the destructor. Each hook costs 16 bytes in the element. `std::list` uses the same two pointers, plus the allocator's overhead and a separate allocation for each node.

## Follow-up questions

- **Who owns the elements?** Not the list. Usually a pool does. Destroying the list only unlinks them.
- **Is it cache-friendly?** Better than `std::list`, because the links and the data share an allocation. Walking it still jumps from object to object. For pure iteration, an array wins.
- **Inheritance or a member hook?** The kernel uses a member and `container_of`, which subtracts the member's offset. Inheritance gets the same effect with a type-safe `static_cast`.
- **Why does the copy constructor matter if orders are never copied?** Someone will put them in a `std::vector`, and a reallocation copies or moves every element. After that, all of them are silently unlinked. Deleting the copy operations is a stricter design.
- **What about an auto-unlinking hook and several threads?** `unlink` writes to both neighbours, so it needs the lock that protects the list. Destroying an element without that lock is a data race.
