We put your array in the part that handles orders, and the average is great. But every so often, one order goes out far later than the rest, and somebody else gets the trade. We traced it to `push_back`.

I don't care about the average any more. **No single `push_back` may be slow.**

The interface stays as it is.
