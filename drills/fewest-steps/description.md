## Task

A cable has to cross a data centre floor. In `floor`, `.` is free and `#` is blocked. Return the fewest steps from one square to another, moving up, down, left or right.

```cpp
struct Pos {
    int row;
    int col;
    bool operator==(const Pos&) const = default;
};

int fewest_steps(const std::vector<std::string>& floor, Pos from, Pos to);
```

## Requirements

- Return 0 if `from` and `to` are the same square, and -1 if there's no route.
- Both positions are on the grid, and on free squares. All rows have the same length.
- O(rows x columns), for grids up to 1,000 x 1,000.

## Example

```cpp
fewest_steps({"..#",
              "#..",
              "..."}, {0, 0}, {2, 0});  // 4
```
