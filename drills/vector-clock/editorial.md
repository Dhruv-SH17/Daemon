Each position answers "how many events on that node do I know about?". Receiving a message merges two sets of knowledge, so take the maximum in each position.

Comparing the vectors as `<` on `std::vector` is the classic slip. That's dictionary order, which always gives an answer, even when the honest answer is "neither".

A **Lamport clock** is the one-number version: `time = max(mine, sent) + 1`. It never contradicts cause and effect, and with node ids as tie-breaks it gives one total order. It can't tell you that two events were concurrent. A vector clock can, at the price of `n` counters per message.
