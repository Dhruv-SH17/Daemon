The sums can't undo a fill on their own, so each fill is kept by id. A bust subtracts it. A correction subtracts the old version and adds the new one.

**The trap** is to erase a fill when it's busted. The exchange may then replay the original after a reconnect, and with nothing to remember it by, it counts again. The entry has to stay, marked as busted. This is a tombstone, the same idea that a database uses for deleted rows.

The solution stores a pointer from each fill to its symbol's totals. That's safe because `std::unordered_map` never moves its elements, even when it rehashes. With a flat hash map it wouldn't be, and you'd store an index instead.

**Follow-up: a bust that arrives before its fill.** Here it returns `false`, and the later fill would count. If the feed can do that, store the bust as a tombstone for an id you haven't seen, so that the fill is ignored when it comes.

**Follow-up: memory.** At 40 to 60 bytes per fill in a node-based map, ten million fills take over half a gigabyte. Clear them when the exchange can no longer bust them, and keep only the totals.
