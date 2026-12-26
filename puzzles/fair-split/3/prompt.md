The small client is happy, and word has got round. The currency desk wants to use it too. Their "shares" are single yen, so **one fill can be a million million of them**.

They tried your code on a quiet afternoon. It's still running.

```cpp
class FairSplit {
public:
    explicit FairSplit(std::vector<std::int64_t> weights);

    std::vector<std::int64_t> split(std::int64_t shares);
};
```

It has to be just as fair as it is now, and the small fills haven't gone away. Ask me how big things can get.
