When you allocate memory, Linux mostly gives you a promise. The real memory arrives later, one page at a time, when you first touch it. That's efficient for ordinary programs. For a trading system it means that the first message of the day can be hundreds of times slower than the second, unless you prepare.

This lesson covers what the kernel does. How the processor translates addresses, and what the TLB is, comes in [Virtual memory in hardware](/learn/virtual-memory-hardware).

## Pages and mappings

Each process has its own **virtual address space**. It's divided into **pages**, 4 KiB each on x86-64 by default. The **page table** maps each virtual page to a **frame** of physical memory, or to nothing.

The kernel also keeps a list of the ranges that the process may use, called mappings. `cat /proc/<pid>/maps` shows them. `mmap` adds a mapping, and `munmap` removes one. `malloc` gets its memory from the kernel through `mmap` or `brk`, and then divides it up itself.

## Page faults

If you touch a page that the page table doesn't map, the processor raises a **page fault**, and the kernel looks at its list of mappings:

- **Not in any mapping:** you get `SIGSEGV`.
- **Minor fault:** the page can be provided without any disk access. The kernel takes a free frame, fills it with zeros and maps it. This costs from a few hundred nanoseconds to over a microsecond.
- **Major fault:** the contents have to come from disk, because it's part of a mapped file or was swapped out. This costs tens of microseconds on a fast SSD, and milliseconds on a hard disk.

Giving out memory on first touch is called **demand paging**. There's a subtle point in it. If the first access is a **read**, the kernel maps one shared page of zeros, read-only. The first write then faults again. So to prepare memory, you must **write** to each page.

`getrusage` and `/usr/bin/time -v` report both kinds of fault.

## Copy-on-write

After `fork`, parent and child share all their private pages, which are marked read-only in both. Whoever writes first takes a fault, and the kernel gives that process its own copy. That's **copy-on-write**.

The parent pays too. In a test with 1,000 pages in use, a child was forked and exited at once. The parent then took 1,000 more faults when it next wrote to its pages, even though nobody else was using them. So don't `fork` from a trading process during the day. Start helpers before you prepare memory, or ask a small separate process to start them.

## Overcommit and the OOM killer

Because memory is given out late, the kernel can promise more than it has. This is **overcommit**, and by default Linux refuses only requests that are obviously too large. So `malloc` rarely returns null, and a shortage shows up later, at a page fault, where there's no way to return an error.

If the kernel can't free enough memory, the **OOM killer** ends a process. It chooses roughly the one that uses the most memory, adjusted by `/proc/<pid>/oom_score_adj`. A value of -1000 protects a process completely. The victim gets `SIGKILL`, so it can't clean up. Look for "Out of memory" in `dmesg`. In a container, reaching the memory limit does the same, although the machine may have plenty free.

## Huge pages

With 4 KiB pages, a 1 GiB table needs 262,144 page table entries, which is far more than the TLB can hold. **Huge pages** of 2 MiB or 1 GiB cover the same memory with 512 entries, or with one. They also cut the number of faults: touching 64 MiB took 16,384 faults with small pages, and 35 with 2 MiB pages.

There are two ways to get them:

| | Explicit (hugetlbfs) | Transparent (THP) |
|---|---|---|
| How | Reserve at boot, then `mmap` with `MAP_HUGETLB` | Automatic, or `madvise(MADV_HUGEPAGE)` |
| Guaranteed | Yes, once the `mmap` succeeds | No: it falls back to small pages |
| Swapped or split | Never | Possible |
| Risk | Reserved memory is lost to others | Stalls while the kernel collects free memory into 2 MiB blocks |

Low-latency systems usually reserve explicit huge pages, and set THP to `madvise` or `never`. Then no background work can change the mappings during the day.

## Locking memory

`mlock` keeps pages in RAM, so that they can't be swapped out. It also brings in any that are missing. `mlockall(MCL_CURRENT | MCL_FUTURE)` covers everything that is mapped now and everything that will be. With `MCL_CURRENT` alone, later allocations aren't covered.

Two limits to remember. An ordinary user may lock only as much as `ulimit -l` allows. And a locked page can still be **moved** by the kernel when it compacts memory, which costs a minor fault. On most kernels, setting `vm.compact_unevictable_allowed` to 0 prevents that.

## Preparing at start-up

1. Allocate everything that you'll need: pools, rings, books.
2. Write to every page of it, from the thread that will use it. The frame then comes from that core's own memory node.
3. Call `mlockall(MCL_CURRENT | MCL_FUTURE)`.
4. Touch the stack too: write to a large local array in each hot thread.
5. Stop `malloc` from giving memory back, with `mallopt(M_TRIM_THRESHOLD, ...)` and `mallopt(M_MMAP_MAX, 0)`, or don't allocate again.

Then check. The minor fault count of the hot threads should stay the same all day.

## Common mistakes

- **Thinking that `reserve` prepares memory.** `vector::reserve` gets address space. The pages arrive on the first write.
- **Warming up with reads.** That maps the shared zero page, and the first write still faults.
- **Checking `malloc` for null and feeling safe.** With overcommit, the failure comes later.
- **Forking after warming up**, which makes every page fault again.

## In an interview

"What happens when you call `malloc`?" leads straight here. Go down in layers: the allocator's own lists, then `mmap` or `brk`, then a page fault on the first touch, then the frame. Finish with how you'd avoid that on the hot path.

Worth being able to say: "Allocation reserves addresses, and the first write pays for the memory. So I write to every page and call `mlockall` at start-up, and then check that the fault count stays flat."
