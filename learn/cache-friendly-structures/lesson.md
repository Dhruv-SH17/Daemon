Two structures can have the same big-O and differ in speed by a factor of ten. The difference is usually how many times each one waits for memory. This lesson shows how to design so that it waits less.

It builds on [the memory hierarchy](/learn/memory-hierarchy) and [cache mechanics](/learn/cache-mechanics). Two facts matter here:

- Memory moves in **lines of 64 bytes**. Touch one byte, and you've paid for all 64.
- A read from L1 takes about 1 ns, and a read from main memory about 100 ns. When you read forwards through memory, the **prefetcher** fetches lines before you ask, and you hardly wait at all.

## Count the misses, not the steps

Suppose you add up a million 8-byte integers.

- In a `std::vector` they're contiguous. Each line brings 8 of them, and the prefetcher keeps ahead.
- In a `std::list`, each is in its own node, and the address of the next node is stored inside this one. So the CPU can't start fetching node 3 until node 2 has arrived. This is **pointer chasing**. If the nodes are scattered, each step can be a full cache miss.

Both are O(n). The list can easily be 50 times slower.

The nodes also waste space. For 16 bytes of data, libstdc++ on x86-64 allocates 32 bytes per `std::list` node and 48 per `std::map` node, before the allocator adds its own overhead.

## Sorted arrays beat small trees

A side of an order book may have 50 price levels of 16 bytes each. That's 800 bytes, or 13 cache lines. Inserting into a sorted vector shifts the elements after the gap, but shifting a few hundred bytes takes only a few nanoseconds. A `std::map` shifts nothing, but it allocates a node, and follows a pointer at each level of the tree.

Put the busy end at the back. Bids are then sorted from worst to best, and a change at the best price moves almost nothing.

The vector loses when it gets large, because the shift is O(n). The crossover depends on the element size and on where the inserts fall. It's often in the hundreds or thousands of elements, so measure it.

## B-trees: make each step read a whole line

For a large ordered map, a binary tree is a poor fit. With a million keys it's about 20 levels deep, and each level is a separate node and perhaps a miss.

A **B-tree** node holds many sorted keys, and has one child more than it has keys. With 16 children per node, a million keys need 5 levels, because 16^5 is just over a million.

```text
binary tree:  1 key read per miss,   20 levels
B-tree:      15 keys read per node,   5 levels
```

Eight 8-byte keys fill one line, so a node of 15 keys takes two lines, which are next to each other. In a **B+ tree**, all the values are in the leaves, and each leaf links to the next. Reading a range is then nearly as fast as scanning an array. Databases use the same idea with disk pages in place of cache lines.

Splitting is what keeps it balanced. When a leaf is full, half its keys move to a new leaf, and the parent gets one more key to tell them apart.

## Indices instead of pointers

A pointer is 8 bytes. If all your nodes live in one array, a 4-byte index can name 4 billion of them. The links take half the space, the nodes stay together, and you can copy or save the whole structure, since an index means the same thing at any address.

An index doesn't tell you that the thing it named has gone, and been replaced. Add a **generation** number to each slot, and raise it when the slot is freed. A handle with an old generation is then detected. This is a **slot map**.

## Split hot from cold

Say each order is 64 bytes, and your risk scan reads only the 8-byte price. Seven eighths of what you load is wasted.

- **Hot and cold split**: keep the few fields that you use on every message together, and move the rest to another array with the same index.
- **Struct of arrays (SoA)**: give each field its own array. A scan of one field then uses every byte that it loads, and the compiler can use SIMD.

```cpp
struct OrdersAoS { std::vector<std::array<std::byte, 64>> orders; };  // array of structs

struct OrdersSoA {                                                    // struct of arrays
    std::vector<std::int64_t> price;
    std::vector<std::uint32_t> qty;
    std::vector<std::uint64_t> id;
};
```

SoA is worse if you usually need every field of one order. That's then one miss per array, instead of one in total. The access pattern decides.

## Common mistakes

- **Choosing by big-O alone.** It ignores the constant, and here the constant can be 100.
- **Testing with a list built in order.** Freshly allocated nodes are often neighbours in memory, so the benchmark looks fine. After a day of adds and erases, they aren't.
- **Keeping pointers into a structure that moves its elements.** That's the usual price of being contiguous.
- **`std::vector<std::unique_ptr<T>>`** for objects that you scan. The pointers are contiguous, but the objects aren't.
- **Forgetting that allocation costs too**, often 20 ns or more, and sometimes far more.

## In an interview

When you're asked which container to use, give the size in bytes first. "Fifty levels of 16 bytes is 13 cache lines, so I'd use a sorted vector with the best price at the back." Then say what would change your mind: more elements, random inserts, or a need for stable pointers.

A good sentence: "Both are logarithmic, but each likely miss in a binary tree halves the search, and each node of the B-tree divides it by 16. That's 5 levels instead of 20 for a million keys."
