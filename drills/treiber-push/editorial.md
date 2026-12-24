Link first, publish second. Until the exchange succeeds, nobody else can see the node, so writing `last->next` needs no synchronisation. The successful exchange is `release`, so a thread that acquires the head sees the node's contents.

On failure, `compare_exchange_weak` puts the new head in `seen`, and `next` **must be set again**. If you set it once before the loop, a retry installs a node that still points at the old head, and everything pushed in between disappears.

The initial load and the failure order can be relaxed, because a push never follows the pointer that it read.

The short form `while (!head.compare_exchange_weak(node->next, node, ...)) {}` works because a failure writes the new head straight into `node->next`. It's neat, but be ready to explain it.

Push is the easy half. It never reads another node, so ABA and memory reclamation can't hurt it. They're both problems of `pop`.

**Say it aloud:** "If the exchange fails, another thread's push succeeded. That's why this is lock-free, though not wait-free."
