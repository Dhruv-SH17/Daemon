"Write a hash map" is a common interview question because it tests so much at once: memory, invariants, edge cases and cost. Nobody expects a full copy of the standard library. They want a small, correct version, and a clear account of its trade-offs.

This lesson assumes that you know about [object lifetime](/learn/object-lifetime) and [big-O and hashing](/learn/complexity-and-hashing).

## Start with the invariant

An **invariant** is a statement that's true before and after every operation. Say it before you write any code. Each function then has one job: do its work, and make the statement true again.

| Container | Invariant |
|---|---|
| Growable array | The first `size` slots hold objects, the rest are raw memory, and `size <= capacity` |
| Chained hash map | Each key is in the list of the bucket that its hash selects, and nowhere else |
| Min-heap | No item is smaller than its parent |
| Trie | The path from the root to a node spells that node's prefix |

Most bugs are a broken invariant on one path, such as the first item, the last item or growth.

## The growable array

When the array is full, allocate a bigger block, move everything across and free the old block. If the capacity **doubles**, adding *n* items moves fewer than 2*n* in total. That's **amortised O(1)** per item: a few additions are slow, but the average is constant. If the capacity rose by a fixed amount instead, the total would be O(n²).

Growth has a second effect: every pointer, reference and iterator into the array is now invalid. That matters more in practice than the cost.

[Vector with the Strong Exception Guarantee](/problems/vector-exception-safety) covers the hard version.

## The hash map

A hash function turns a key into a large number. The low bits choose a **bucket**. Two keys can choose the same one, which is a **collision**, so you need a plan for that.

**Chaining** gives each bucket a linked list:

```text
bucket 0:  -> [id 40] -> [id 16]
bucket 1:
bucket 2:  -> [id 18]
```

**Open addressing** keeps the entries in the array itself. If a slot is taken, it tries another, usually the next one:

```text
slot:   0        1        2        3
       [id 40]  [id 16]  [id 18]  empty       16 wanted slot 0, and moved along
```

| | Chaining | Open addressing |
|---|---|---|
| Memory | One allocation per entry | One array |
| Cache misses per lookup | Usually 2 or more | Usually 1 |
| Pointers to values | Stable until erased | Lost when the table grows, and sometimes on erase |
| Erase | Unlink the node | Needs care, so that later entries can still be found |
| How full it can be | 1 entry per bucket on average is fine | Slows down sharply above about 80% |

The **load factor** is the number of entries divided by the number of buckets. When it passes a limit, double the table and place every entry again, because each one's bucket depends on the table size.

Here is the core of a chained erase. It walks with a pointer to the link, so removing the first node isn't a special case:

```cpp
struct Node { std::uint64_t key; int value; Node* next; };

bool erase(Node*& head, std::uint64_t key) {
    for (Node** link = &head; *link; link = &(*link)->next) {
        if ((*link)->key != key) continue;
        Node* dead = *link;
        *link = dead->next;
        delete dead;
        return true;
    }
    return false;
}
```

If the table size is a power of two, only the low bits of the hash count. Ids that are all multiples of 8 would then use one bucket in eight. So mix the bits first. In libstdc++, `std::hash` of an integer is the integer itself, so it does no mixing.

## The heap

A **binary heap** gives you the smallest item in O(1), and adds or removes in O(log n). It's a tree stored in an array, level by level, with no pointers:

```text
index:   0  1  2  3  4          children of i:  2i + 1 and 2i + 2
value:   1  3  2  9  4          parent of i:    (i - 1) / 2
```

To add, put the item at the end and swap it up while it's smaller than its parent. To remove the smallest, move the last item to the root and swap it down, always with its **smaller** child.

Use a heap when you repeatedly need the next smallest item, such as the next timer to fire. Don't use one to look things up: finding an arbitrary item takes O(n).

## The trie

A **trie** stores strings by letter. Each node has one link per possible next letter, and a flag that says "a whole word ends here". Lookup takes one step per letter, however many words are stored. It answers questions that a hash map can't, such as "which symbols start with VO?"

It uses a lot of memory. With 26 links of 4 bytes, each node takes over 100 bytes.

## Which one?

| You need | Use |
|---|---|
| Items in order of arrival, by position | Array |
| Lookup by exact key | Hash map |
| The smallest, again and again | Heap |
| Order, ranges, or "the next one above" | Sorted array if small, B-tree if large |
| Prefixes | Trie |
| Least recently used, or removal from the middle by pointer | Linked list, usually with a hash map beside it |

## Common mistakes

- **Reading `node->next` after `delete node`**, or after relinking it. Save it first.
- **Growing before checking for a duplicate.** The table then grows for an insert that does nothing.
- **Forgetting the copy operations.** A class that owns raw pointers and has a default copy constructor frees everything twice. Delete the copies, or write them.
- **Holding a reference into a vector while you push to it.**
- **Sifting down to the left child only.**

## In an interview

Ask first: how many items, which operations are most frequent, must pointers stay valid, one thread or many? Say the invariant, write the smallest interface, then test it aloud on empty, one item, and growth.

Then expect "how would you make it faster?" A good answer names the real cost: "Each lookup misses the cache twice, once for the bucket and once for the node. I'd move to open addressing, and give up stable pointers."
