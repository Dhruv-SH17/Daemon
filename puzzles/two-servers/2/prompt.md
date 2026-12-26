It works, and it's already caught something: the servers disagreed this morning. It took us an hour to find out that one trade was missing.

It's nearly always just **one trade, on one side**. So I'd like the summaries to say which one it is, and which server doesn't have it.

```cpp
struct Differences {
    std::vector<std::uint64_t> only_here;   // in this set, but not in the other
    std::vector<std::uint64_t> only_there;  // in the other set, but not in this one
};

// add, remove and same stay as they are
std::optional<Differences> differences(const Summary& other) const;
```

For example, if `a` has 101, 102 and 103, and `b` has 101 and 103:

```cpp
a.differences(b);   // only_here {102}, only_there {}
b.differences(a);   // only_here {}, only_there {102}
```

I said "nearly always". Ask me about the rest.
