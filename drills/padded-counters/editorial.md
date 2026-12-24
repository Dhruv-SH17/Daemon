`alignas(64)` does two jobs. It makes each shard start on a line boundary, and it rounds `sizeof(Shard)` up to 64, because an array's elements must all be aligned. Adding 56 bytes of padding by hand only does the second. The shards are then 64 bytes apart but can start anywhere, so the first or last one can share a line with a neighbouring object.

The standard has `std::hardware_destructive_interference_size` for this. GCC warns if you use it in a header, because its value can change with compiler flags. A named constant of 64 is common. Some code uses 128, since Intel's adjacent-line prefetcher fetches lines in pairs.

The cost is a slower `total`, which reads one line per shard. That's a good trade when writes are frequent and reads are rare.
