Split each sample, add 1 to the total of every *distinct* function, and add 1 to the self count of the last one. The trap is recursion: counting every appearance can give a function more than 100% of the time.

The solution stores the number of the last sample that touched each function, which avoids building a set for every stack. The cost is O(L log F) for L names in all and F distinct functions.

In a flame graph, a box's width is the time spent in that function and everything it called. The part of its top edge with nothing above it is self time.
