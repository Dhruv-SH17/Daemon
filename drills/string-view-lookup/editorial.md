`find(const Key&)` needs a real `std::string`, so the lookup allocates whenever the name doesn't fit in the string's internal buffer (15 characters in libstdc++).

C++20 added **heterogeneous lookup** for unordered containers. If both the hash and the equality define `is_transparent`, `find` accepts anything they can handle. `std::equal_to<>`, with empty brackets, already compares any two types. You only write the hash. It must give the same answer for a `string` and an equal `string_view`, which the standard guarantees for `std::hash`.

For `std::map` it's simpler, and has worked since C++14: use `std::map<std::string, int, std::less<>>`.

**Say it aloud:** "Both the hash and the equality need to be transparent. With only one, the map falls back to building a key."
