When `write` returns, your data is almost certainly not on the disk. Knowing where it is, and what could still lose it, matters in two places: records that must survive a crash, such as orders and positions, and hot threads that must never wait for a disk.

## Three tables

An open file involves three objects:

```
descriptor (a number, per process)
   --> open file description (position, flags)
         --> inode (the file itself: size, owner, location of the data)
```

`open` creates a new open file description. `dup` and `fork` copy only the descriptor, so both copies share **one position**. If parent and child write through copies of the same descriptor, the writes follow each other. If each opens the file itself, each has its own position, and they overwrite one another. To avoid that, open with `O_APPEND`: every write then goes to the current end, in one step.

A **directory** is a list of names and inode numbers. So a name isn't the file. You can delete a file that's open, and it lives on until the last descriptor closes. That's why a deleted log can still fill the disk, until the program that writes it is restarted.

## The path of a write

```
your buffer (stdio, ofstream)   -- flush -->
page cache (kernel memory)      -- write-back, or fsync -->
disk's own cache                -- flush command -->
permanent storage
```

| The data has reached | Survives a program crash | Survives a power cut |
|---|---|---|
| Your buffer | No | No |
| The page cache | Yes | No |
| Permanent storage | Yes | Yes |

**Your buffer.** `printf` and `ofstream` collect small writes, so that a hundred of them cost one system call. On a terminal, `stdout` is flushed at each new line. When it's redirected to a file or pipe, it's flushed only when the buffer is full. That's why the last lines of a log vanish when a program crashes. `std::endl` flushes every time, which makes it slow in a loop.

**The page cache.** The kernel keeps file pages in free memory. A read that finds its page there costs a copy and no disk access. When it sees you reading in order, it fetches the next pages early, which is called read-ahead. A write copies your data into the cache, marks the page **dirty** and returns. In a test on a laptop in WSL, a 4 KiB `write` took about 0.9 µs, and `write` followed by `fsync` took about 5 ms. That's 5,000 times longer.

**Write-back.** Kernel threads write dirty pages out later. By default they wake every 5 seconds and write pages that have been dirty for over 30 seconds, or earlier if more than 10% of available memory is dirty.

## fsync

`fsync(fd)` waits until the file's data and metadata are on permanent storage. `fdatasync` skips metadata that isn't needed to read the data back, such as the modification time, so it can be cheaper.

Three facts that catch people out:

- **`close` doesn't sync**, and nor does flushing your own buffer.
- **A new file's name is stored in its directory.** To be sure that the name survives, `fsync` the directory as well.
- **If `fsync` fails, the data may be gone.** Linux can mark the pages clean after a failed write, so trying again may report success without having written them. Treat it as lost.

To replace a file safely: write a temporary file in the same directory, `fsync` it, `rename` it over the old one, then `fsync` the directory. `rename` is atomic, so readers see the old file or the new one. You'll write this in a drill.

## Many records, one fsync

An order log can't afford an `fsync` for each record at milliseconds each. **Group commit** collects the records that arrive while one sync is running, then writes and syncs them all together. The rate goes up by the size of the group, and each record waits for at most about two syncs.

Many trading systems go further and don't wait for a disk at all. They send each record to a second machine, and count it as safe once that machine has it in memory. A network round trip inside a data centre takes tens of microseconds or less.

## Why a log line can stall you

`write` to a file is usually about a microsecond, but not always. It can block for milliseconds when:

- too much memory is dirty (20% of available memory by default), so the kernel makes **the writer** help to write it out
- the page that you're changing is being written to disk at that moment
- the file system's journal is busy with someone else's `fsync`.

So the average looks fine and the worst case is terrible. That's why hot threads don't write to files. They put the raw values in a ring, and [another thread](/problems/async-logger) formats and writes them.

## Other ways to reach a file

- **`mmap`** makes the page cache itself appear in your address space. There's no copy and no system call per access, but the first touch of each page faults. `msync` is its `fsync`. It suits random access to large files, and sharing between processes. A disk error arrives as `SIGBUS`.
- **`O_DIRECT`** moves data between your buffer and the disk without the page cache. Buffers, offsets and sizes must be aligned, usually to 512 bytes or 4 KiB. Databases use it, because they keep their own cache. It isn't a replacement for `fsync`: the disk's own cache and the metadata still need one.
- **`O_SYNC` and `O_DSYNC`** make every write behave as though `fsync` or `fdatasync` followed it.

## Common mistakes

- **Saying "it's saved" after `write` or `flush`.**
- **Truncating and rewriting a file in place.** A crash in between leaves neither version.
- **Benchmarking disk reads from the page cache.** The second run measures memory. Drop the cache first, or use a file much larger than RAM.
- **Ignoring short writes and errors from `write`, `fsync` and `close`.**

## In an interview

"What happens when you call `write`?" is the common opening. Follow the data through each layer, and say what loses it at each point. If you're asked to design a durable log, bring up group commit and what `fsync` costs before you're asked.

Worth being able to say: "Flush moves data from my process to the kernel, and `fsync` moves it from the kernel to the disk. Only the second survives a power cut."
