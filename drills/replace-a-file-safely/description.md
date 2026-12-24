## Task

Replace the contents of a file. If the power fails at any moment, the file must hold either all of the old contents or all of the new.

```cpp
void replace_file(const std::string& path, std::string_view contents);
```

## Requirements

- When the function returns, the new contents are on disk under `path`, and will survive a power cut. `path` may not exist yet.
- `path` never refers to a missing, empty or partly written file, at any point. Another process that opens it sees one version or the other.
- On failure, throw `std::system_error` with the `errno` value. The old file is then unchanged, and no temporary file is left behind. The exception is a failure after the rename, when the new contents are already in place.
- Use a temporary file **in the same directory** as `path`. No other process writes to `path` at the same time.
- Use `rename`, and `fsync` or `fdatasync`. The tests replace these functions to check the order of your calls.
- `path` may have no directory part, as in `"state.json"`.

## Example

```cpp
replace_file("positions.txt", "AAPL 100\n");
replace_file("positions.txt", "AAPL 250\n");  // readers see 100 or 250, never an empty file
```
