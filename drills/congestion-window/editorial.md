The two growth rules explain TCP's shape. Slow start adds a segment per acknowledgement, which doubles the window every round trip. Congestion avoidance adds a segment per round trip. A loss halves the window. Plotted over time, that's the famous sawtooth.

Three duplicates and a timeout are treated differently because they carry different news. Duplicates mean that later data is still arriving, so the network works and one segment was lost. A timeout means nothing is arriving, so the sender starts again almost from nothing.

The temporary inflation during recovery often confuses people. Each duplicate says that one more segment has left the network, so one more may enter. The extra is removed when recovery ends.

Linux uses CUBIC by default, whose growth depends on the time since the last loss rather than on the round trip. The phases have the same names. Many systems also use SACK, so the sender learns exactly which ranges arrived.

**Say it aloud:** "Slow start is exponential growth up to `ssthresh`, then linear growth. Three duplicate acknowledgements halve the window, and a timeout sends it back to one segment."
