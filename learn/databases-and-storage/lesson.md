A database promises to keep your data, find it quickly and let many people use it at once. Each promise has a standard technique behind it. Interviewers ask about these because the same techniques turn up in order gateways, matching engines and tick stores.

## Surviving a crash: the write-ahead log

Changing data in place is dangerous. If the power fails halfway through, the file holds half of an update. So databases first add a description of the change to a **write-ahead log** (WAL), and force it to the disk. Only then do they change the real data, at leisure. After a crash, they replay the log.

Three details matter:

- **`write` isn't enough.** It copies data to the kernel's memory. `fsync` asks for it to reach the disk. That costs tens of microseconds on a data-centre SSD with power-loss protection, and often milliseconds on a consumer one.
- **Checksums.** A crash can leave a torn record at the end of the log. Recovery checks each record and stops at the first bad one.
- **Group commit.** One `fsync` can cover hundreds of waiting transactions. That's how databases commit far more often than the disk can sync.

A **checkpoint** saves the current state so that older parts of the log can be dropped.

## Finding data: indexes

Without an index, finding a row means reading them all. Two structures dominate.

A **B-tree** (in practice a B+ tree) is a sorted tree with wide nodes, the size of a disk page. With 8 KB pages, each node has hundreds of children, so three or four levels reach hundreds of millions of rows. The upper levels stay in memory, and a lookup costs about one disk read. The leaves are linked in order, so range queries are fast.

An **LSM tree** collects writes in a sorted table in memory, then writes it out as an immutable sorted file. A background **compaction** merges the files. Writes are sequential and cheap. A read may have to look in several files, so each has a **Bloom filter**, a small summary that can say "definitely not here". Because the files never change, a delete writes a **tombstone**, a marker that hides older values of the key until compaction removes them.

| | B-tree | LSM tree |
|---|---|---|
| Writes | In place, scattered | Sequential, fast |
| Reads | One place to look | Several, helped by filters |
| Used by | PostgreSQL, MySQL's InnoDB | RocksDB, Cassandra |

An index isn't free. Every insert must update every index on the table.

An index on `(symbol, time)` finds one symbol's rows for a period quickly, because they're next to each other. It hardly helps a query on `time` alone, just as a phone book sorted by surname doesn't help you find first names. Put the columns that you test for equality first, and the range last.

## Transactions and isolation

A **transaction** is a group of changes with four properties, called ACID:

- **Atomic:** all or nothing.
- **Consistent:** the rules you declared still hold.
- **Isolated:** transactions running at the same time don't disturb each other.
- **Durable:** once committed, it survives a crash.

Full isolation is expensive, so databases offer levels. Each allows certain surprises:

| Level | What can still go wrong |
|---|---|
| Read committed | The same query in one transaction gives different answers |
| Repeatable read, or snapshot | Two transactions each read, then write **different** rows, and break a rule together |
| Serialisable | Nothing: the result is as if they ran one at a time |

The names aren't used consistently. PostgreSQL defaults to read committed, and MySQL to repeatable read, and their repeatable reads differ in detail.

That second surprise is called **write skew**. Suppose that a rule says two accounts must total at least 0. Each transaction checks the total, sees 100, and takes 100 from a different account. Neither wrote what the other wrote, so snapshot isolation allows both.

The **lost update** is more common: two programs read a balance of 100, each adds 10, and both write 110. Do the sum in the database, with `UPDATE ... SET balance = balance + 10`, or lock the row with `SELECT ... FOR UPDATE`.

Many databases use **MVCC**, multi-version concurrency control. A write creates a new version of the row, so readers see an old, consistent version without blocking anyone.

## Storing by column

A row store keeps each trade together. That's good for "show me order 17". Research asks a different kind of question: "what was the average price of one symbol over a year?". That needs two or three columns out of fifty, over a billion rows.

A **column store** keeps each column in its own array or file.

- **It reads only the columns it needs.**
- **It compresses well.** Similar values are side by side. Sorted times can be stored as small differences.
- **It suits the CPU.** A scan is a loop over an array, which is ideal for the cache, the prefetcher and SIMD. It's the [struct of arrays](/problems/soa-filter) idea applied to a disk.

The cost is that inserting or changing one row touches every column.

## Tick databases and kdb+

**kdb+**, with its language q, has been a standard choice for market data for decades. Its usual layout shows the ideas well:

- Today's data is in memory, and is written to disk at the end of the day.
- On disk, there's a folder for each **date**. In it, each table has a folder with one file for each column. A query for one day opens only that date's folder.
- Within a date, rows are sorted by symbol and then by time, and the symbol column is marked as **parted**. All of one symbol's rows are together, so finding them is one lookup and one sequential read.
- Files are memory-mapped, so the page cache does the caching.
- Text symbols are stored as integers that refer to one shared list.

Its best-known query is the **as-of join**, `aj`: for each trade, find the latest quote at or before it. You'll write one in the drills. Newer column stores such as ClickHouse and DuckDB, and Parquet files, use many of the same ideas.

## Common mistakes

- **Believing that `write` means saved.** Without `fsync`, a power cut can lose it.
- **Adding an index for every query.** Writes get slower with each one.
- **Read, then decide, then write,** without a lock or a constraint. It works until two users do it together.
- **Joining on the nearest quote** instead of the latest earlier one. That uses the future.

## In an interview

Ask about the reads and writes before you name a product: how much, how often, and by which key. Then justify: "It's append-only and we scan a few columns over long ranges, so I'd use a column store, partitioned by date and sorted by symbol and time." If durability comes up, say when you would `fsync` and what you'd lose without it.
