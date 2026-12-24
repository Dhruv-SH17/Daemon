## Task

A profiler shows that `std::vector<Note>` spends its time allocating strings, although `Note` has a move constructor. Fix `Note` so that nothing is copied unless the caller asks for a copy.

```cpp
class Note {
public:
    explicit Note(std::string text);
    void add_tag(std::string tag);
    const std::string& text() const;
    const std::vector<std::string>& tags() const;
    // copyable and movable
};
```

## Requirements

- Moving a `Note`, by construction or assignment, allocates nothing and is `noexcept`. The source ends up with empty text and no tags.
- When a `std::vector<Note>` grows, the only allocation is the vector's own new array.
- The constructor and `add_tag` don't copy a string that the caller moved in.
- `Note` can still be copied, and copies are independent.
- Keep the public interface. The bodies, and which special members you declare, are up to you.

## Example

```cpp
std::string body(100, 'x');
Note a(std::move(body));   // no allocation: the string is moved all the way in
Note b = std::move(a);     // no allocation: a.text() is now empty
```
