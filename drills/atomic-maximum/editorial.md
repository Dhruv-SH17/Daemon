Load the current value, and stop at once if it's already large enough. Otherwise try to swap in the new one. If another thread changed the target first, the failed exchange refreshes `seen`, and the loop **compares again**.

The two usual mistakes are checking and then storing, which can overwrite a larger value written in between, and retrying without repeating the comparison, which does the same thing more slowly.

Stopping early also avoids taking the cache line for writing. In practice most calls don't raise the maximum, so that keeps the line shared between cores. C++26 adds `fetch_max` to `std::atomic`.
