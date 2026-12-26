Let's start with something you use every day. Write me an array that grows.

```cpp
template <class T>
class Array {
public:
    void push_back(T value);
    T& operator[](std::size_t i);
    std::size_t size() const;
};
```

```cpp
Array<std::string> names;
names.push_back("bid");
names.push_back("ask");
names[1];         // "ask"
names.size();     // 2
```

It's for anything we might want to store, and we don't know how many there will be. What would you like to know about T?
