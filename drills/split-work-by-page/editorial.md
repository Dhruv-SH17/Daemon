Work in pages, and convert to elements at the end. Defining only `start(t)`, and using `start(i + 1)` as the end, guarantees that the parts meet exactly, with no gaps and no overlap.

`t * base + min(t, extra)` is worth remembering. It spreads a remainder over the first few threads. The common shortcut of giving the whole remainder to the last thread can nearly double that thread's work: with 7 pages and 4 threads, the last one would get 4 pages and the others 1.

An array from `std::vector` or `malloc` doesn't start on a page boundary. Use `std::aligned_alloc` or `mmap`. `std::vector` has a second problem: its constructor writes every element, so the thread that creates it touches every page first.
