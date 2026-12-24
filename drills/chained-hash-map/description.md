## Task

Write a hash map from a 64-bit id to a value. Each bucket is a singly linked list of nodes, which is called **chaining**.

```cpp
template <class V>
class ChainedMap {
public:
    bool insert(std::uint64_t key, V value);  // false if already present
    V* find(std::uint64_t key);               // nullptr if absent
    bool erase(std::uint64_t key);            // false if absent
    std::size_t size() const;
    std::size_t buckets() const;
};
```

## Requirements

- It starts with 8 buckets. The bucket for a key is `mix(key) & (buckets() - 1)`. `mix` is in the starter.
- The bucket count doubles only when an insert would otherwise make `size() > buckets()`. It never shrinks.
- Growing relinks the existing nodes. It doesn't create new ones, so a pointer from `find` stays valid until that key is erased.
- An insert that finds the key already present changes nothing.
- No memory leaks. The map isn't copyable.
- `V` may be move-only. Don't use `std::unordered_map` or `std::map`.

## Example

```cpp
ChainedMap<int> m;
m.insert(7, 100);  // true
m.insert(7, 200);  // false: still 100
*m.find(7);        // 100
m.erase(7);        // true
m.find(7);         // nullptr
```
