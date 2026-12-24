One mutex guards everything. The work is in deciding what goes inside it.

**Public functions lock, private functions assume the lock.** `apply_all` locks once and calls `apply_one` for each fill, and `apply` is a batch of one. Two shortcuts fail:

- `apply_all` calls the public `apply` with the lock held. A `std::mutex` can't be locked twice by the same thread, so it deadlocks.
- `apply_all` calls the public `apply` with no lock of its own. Nothing deadlocks and ThreadSanitizer is happy, but a report can show one leg of a spread, with a huge position that never existed. This is a race condition without a data race, and no tool finds it for you.

`snapshot` copies under the lock and sorts after releasing it, so that fills wait for as short a time as possible.

**Follow-up: 5,000 symbols, and the copy takes too long.** In rising order of effort:

1. Reserve the memory before taking the lock, and store symbol ids instead of strings, so the copy is one `memcpy`.
2. Let one thread own all the state. Fills and requests for reports reach it through queues, and there's no lock at all.
3. Publish an immutable version for readers after each batch, through `std::atomic<std::shared_ptr<const State>>`. Readers never wait, and the writer pays for the copying.

**Follow-up: a lock for each symbol?** It lets fills for different symbols go in together. But `apply_all` and `snapshot` then need several locks at once, always taken in the same order, and `fills_` needs one of its own. Measure before you do that.
