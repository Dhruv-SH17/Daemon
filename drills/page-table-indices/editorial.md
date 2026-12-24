A 4 KiB table of 8-byte entries has 512 entries, so each index is 9 bits. Four of them plus the 12-bit offset make 48.

The canonical rule splits the address space in two. On Linux, user space is the lower half, where bit 47 is 0, and the kernel is in the upper half. The unused top 16 bits are tempting as a place to hide a tag, for example to avoid the ABA problem, but you must restore them before you use the pointer.

Right-shifting a negative signed integer is well defined as an arithmetic shift since C++20. Newer server CPUs can add a fifth level, for 57-bit addresses.
