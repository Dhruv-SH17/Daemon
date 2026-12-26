Now they want to undo. But not only undo: they go back to an old version, carry on from there, then change their mind and go back to the one they'd left. **No version is ever lost**, and they can read any of them at any time.

The empty document is version 0. Each edit that works makes a new version, with the next number.

```cpp
std::int64_t version() const;            // the version you're on
bool go_back(std::int64_t version);      // move to another one, and carry on from there
std::int64_t size(std::int64_t version) const;
std::optional<char> at(std::int64_t version, std::int64_t k) const;
```

There's one more thing. They keep saying "I had a good paragraph in an earlier version", so let them paste from **any** version into the one they're on:

```cpp
bool copy_from(std::int64_t version, std::int64_t from, std::int64_t length, std::int64_t to);
```

```cpp
Document doc;
doc.insert(0, "good");            // version 1: "good"
doc.insert(0, "very ");           // version 2: "very good"
doc.go_back(1);
doc.insert(0, "a ");              // version 3: "a good"
doc.copy_from(2, 0, 5, 2);        // version 4: "a very good"
doc.at(2, 0);                     // 'v'
doc.at(4, 0);                     // 'a'
```

Everything you had before still works, on the version you're on. The documents are as long as ever.
