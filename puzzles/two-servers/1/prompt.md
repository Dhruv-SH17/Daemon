We have two servers that each keep a record of the day's trades. They should hold exactly the same trades, but they hear about them in different orders, and sometimes one of them misses something.

I'd like to check during the day that they agree. Each has millions of trade ids and the link between them is slow, so I don't want to send the ids. Each server keeps a small summary up to date, one sends its summary across, and we compare the two.

```cpp
class Summary {
public:
    void add(std::uint64_t id);
    void remove(std::uint64_t id);  // trades get cancelled
    bool same(const Summary& other) const;
};
```

For example:

```cpp
Summary a, b;
a.add(101), a.add(102);
b.add(102), b.add(101);
a.same(b);      // true
b.remove(101);
a.same(b);      // false
```

"Small" and "the same" could each mean several things. What do you need to know?
