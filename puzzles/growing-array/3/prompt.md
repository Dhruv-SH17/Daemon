No more late orders. But now there's one of these for every instrument, thousands of them, and the machine is running out of memory. When I look inside, too much of it isn't elements. In some designs, close to half is room that's been set aside and isn't used.

I want to keep everything we have. No slow `push_back`, and quick indexing. But **everything you allocate beyond the elements has to be tiny next to them**, at every moment, however large the array gets.

Same interface.
