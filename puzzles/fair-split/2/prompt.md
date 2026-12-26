That was fine for one fill. But a real order fills in **lots of little pieces through the day**, and we have to tell the clients about each one as it happens.

One of our smaller clients has just rung. The order has been filling all morning, and they've had almost nothing. I checked your split of each fill, and there's nothing wrong with any of them.

```cpp
class FairSplit {
public:
    explicit FairSplit(std::vector<std::int64_t> weights);

    std::vector<std::int64_t> split(std::int64_t shares);  // called for every fill
};
```

Make the day fair, whenever a client happens to ring. We can't take shares back once we've told someone they're theirs.
