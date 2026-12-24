## Task

Several threads will each initialise, and then process, one part of a large array. Split the array so that no two threads touch the same page. Each page then ends up on the right NUMA node, and no cache line is shared.

```cpp
struct Range { std::size_t begin, end; };   // elements from begin up to, not including, end

Range part(std::size_t n, std::size_t elem_size, std::size_t threads, std::size_t i);
```

`part` returns the elements for thread `i`, from 0 to `threads - 1`.

## Requirements

- The array has `n` elements of `elem_size` bytes, and starts at the beginning of a 4 KiB page. `elem_size` is a power of two from 1 to 4096.
- The parts are in order and cover the array exactly: part 0 begins at 0, each part begins where the last one ended, and the final one ends at `n`.
- No page belongs to two parts.
- The parts' page counts differ by at most one, and the larger ones come first. The last page of the array counts as a page, even if it's partly filled.
- If there are more threads than pages, the extra threads get an empty range, with `begin == end`.

## Example

10,000 elements of 8 bytes take 20 pages (512 elements each, and the last page is partly filled). With 3 threads, they get 7, 7 and 6 pages:

```cpp
part(10000, 8, 3, 0);  // {0, 3584}
part(10000, 8, 3, 1);  // {3584, 7168}
part(10000, 8, 3, 2);  // {7168, 10000}
```
