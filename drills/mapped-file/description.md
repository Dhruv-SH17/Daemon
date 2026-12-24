## Task

Give read-only access to a whole file through `mmap`, with no copying.

```cpp
class MappedFile {
public:
    explicit MappedFile(const std::string& path);  // throws std::system_error
    ~MappedFile();
    MappedFile(MappedFile&& other) noexcept;
    MappedFile& operator=(MappedFile&& other) noexcept;
    MappedFile(const MappedFile&) = delete;
    MappedFile& operator=(const MappedFile&) = delete;

    std::string_view bytes() const;
};
```

## Requirements

- `bytes()` views the mapping itself. Don't read the file into a buffer.
- If the file can't be opened or mapped, throw `std::system_error` with the `errno` value as its code.
- An empty file is valid, and gives an empty view.
- No descriptor stays open after the constructor, whether it succeeds or throws.
- A moved-from object is empty. Every mapping is unmapped exactly once.

## Example

```cpp
MappedFile f("ticks.csv");
auto lines = std::ranges::count(f.bytes(), '\n');
```
