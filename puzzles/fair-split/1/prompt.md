Several clients want the same stock, so we send one order for all of them. Each client has a weight, for how big a part of it is theirs. When the order fills, we have to share out what we got.

```cpp
class FairSplit {
public:
    explicit FairSplit(std::vector<std::int64_t> weights);

    // How many shares each client gets.
    std::vector<std::int64_t> split(std::int64_t shares);
};
```

```cpp
FairSplit order({5, 3, 2});
order.split(10);   // {5, 3, 2}
```

They're whole shares, and it should be fair. What would you want to ask me about that?
