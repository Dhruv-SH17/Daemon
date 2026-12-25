The addresses in your program aren't real. Every load, store and instruction fetch uses a **virtual address**, and the CPU has to turn it into a **physical address** in the memory chips before it can use the data. It does this billions of times a second, so there's a cache for it, called the TLB. When that cache misses, every access gets slower, and no change to your algorithm will explain why.

This lesson is about the hardware. What the operating system does with it, such as page faults and swapping, is in [Virtual memory and paging](/learn/virtual-memory-and-paging).

## Why bother?

Each process gets its own private set of addresses. Address `0x1000` in one process and in another are different memory. That keeps processes apart, lets the kernel put physical memory wherever it likes, and lets two processes share memory when they want to.

## Pages

Translating each byte separately would need an enormous table. Instead, memory is divided into **pages** of 4 KiB. The table maps a virtual page to a physical page, called a **frame**. The lowest 12 bits of the address, the **offset** within the page, stay the same.

```
virtual address    0x7F12'3456'7123
page number        0x7F12'3456'7        looked up in the table
offset                          123     kept
```

## Four levels

A process on x86-64 has 48 bits of address space. A flat table would need 2^36 entries of 8 bytes, or 512 GiB, for each process. As most of the space is unused, the table is a **tree** instead.

Each node of the tree is one 4 KiB page with 512 entries of 8 bytes. It takes 9 bits to choose one of 512, so the address splits like this:

```
| 47 ... 39 | 38 ... 30 | 29 ... 21 | 20 ... 12 | 11 ... 0 |
|  level 4  |  level 3  |  level 2  |  level 1  |  offset  |
|  9 bits   |  9 bits   |  9 bits   |  9 bits   | 12 bits  |
```

To translate an address, the hardware starts from the root, whose physical address is in the register `CR3`. It reads one entry at each level, and each entry says where the next table is. The last one gives the frame. This is a **page walk**.

Branches of the tree that aren't used don't exist, so a small process needs only a few tables.

Each entry also has flag bits: whether it's present, whether it can be written, whether user code may use it, and whether code may run from it. If the check fails, the CPU raises a **page fault** and the kernel takes over.

## The TLB

A page walk is four memory reads, one after another, to do the one read that you asked for. So the CPU remembers recent translations in the **translation lookaside buffer** (TLB).

| | Typical entries | Cost |
|---|---|---|
| L1 data TLB | 64 to 96 | none, looked up alongside L1 |
| L2 TLB | 1,500 to 4,000 | about 7 cycles |
| Page walk | | tens of cycles, or hundreds if the tables aren't cached |

The amount of memory that the TLB covers is its **reach**: entries times page size. With 64 entries, L1 reach is 64 * 4 KiB = 256 KiB. With 2,048 entries, L2 reach is 8 MiB. That's *less* than many L3 caches. So your data can be in the cache, and still need a page walk to find it.

The TLB also explains why packing data tightly matters twice. If you use one 64-byte line from each of 1,000 pages, that's only 64 KiB of cache, but 1,000 TLB entries.

## Huge pages

x86-64 can also map **2 MiB** and **1 GiB** pages. The walk stops one or two levels early, and the entry maps the whole region.

Two things improve. One TLB entry covers 512 times as much memory, so 2,048 entries reach 4 GiB. And the walks that remain are shorter.

In a test on a Zen 5 laptop, dependent random reads in a 1 GiB array took 155 ns each with 4 KiB pages, and 134 ns with 2 MiB pages. The data misses the caches in both cases. The difference is the cost of translation.

On Linux, ask for them with `mmap` and `MAP_HUGETLB`, or with `madvise(p, size, MADV_HUGEPAGE)`. Touch the memory at start-up, so that no page fault happens later.

## Context switches and shootdowns

A TLB entry belongs to one process. When the kernel switches processes, it changes `CR3`, and the old entries are no longer valid. Early CPUs threw them all away. Modern ones tag each entry with an **address space id** (PCID on x86-64), so entries from several processes can live side by side. Switching between threads of the *same* process keeps the TLB as it is.

Each core has its own TLB. When a thread unmaps memory, the kernel must make every core that runs the process drop its entry. It usually does so with an interrupt, called a **TLB shootdown**. A thread that never makes a system call can still be interrupted, because another thread of the same process called `munmap`. This is one reason why low-latency programs allocate everything at start-up.

## Common mistakes

- **Mixing up a TLB miss and a page fault.** A TLB miss is handled by the hardware, in tens to hundreds of cycles. A page fault goes to the kernel, and takes about a microsecond or much more.
- **Thinking that `malloc` gives you physical memory.** For a large block, it reserves addresses. A frame arrives at the first touch.
- **Expecting huge pages to fix cache misses.** They only make translation cheaper.
- **Using the spare top 16 bits of a pointer** and forgetting to restore them. The CPU faults if bits 48 to 63 aren't copies of bit 47.

## In an interview

You may be asked to walk through what happens on a memory access. Go in order: "The core looks in the TLB. On a miss, the hardware walks up to four levels of page table from CR3. If the entry isn't present, that's a page fault, and the kernel maps the page or kills the process. With the physical address, it goes on to L1, L2, L3 and memory."

If you're asked why random access to a big hash table is slow, mention both misses: "Each lookup misses the cache, and probably the TLB too. Huge pages fix the second."
