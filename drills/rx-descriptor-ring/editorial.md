Three positions describe everything: `next_ <= head_ <= tail_`. Frames between `next_` and `head_` wait for the driver. Descriptors between `head_` and `tail_` are free for the card. The rest, up to `size` in total, have been handled but not given back.

It's the same single-producer, single-consumer queue you'd write between two threads. Here the producer is a device, and the shared memory is written by DMA.

Real details this model leaves out:

- **Ordering.** The driver must read `done` before the rest of the descriptor, and must fill in descriptors before it writes the doorbell. That's acquire and release again, with a device on the other side.
- **Doorbells are writes across PCIe.** They cost far more than a write to cached memory, so batching pays. Batch too much, though, and the card runs out of descriptors in a burst.
- **The ring is the shock absorber.** A 1,024-entry ring at 1 million packets per second covers about 1 ms of the driver being busy elsewhere. After that, packets are lost, and no application counter shows it. Look for `rx_missed` or `rx_no_buffer` style counters from `ethtool -S`. The names vary by driver.

**Say it aloud:** "The card owns descriptors up to the tail. If the driver doesn't give them back fast enough, the card drops packets before the kernel even sees them."
