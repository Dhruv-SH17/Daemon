I'm writing a text editor, and it only knows two edits. You can type some text at a position, or you can copy part of the document and paste it at a position. After any number of edits, I want to know which character is at a given place.

```cpp
class Document {
public:
    bool insert(std::int64_t to, std::string_view text);
    bool copy(std::int64_t from, std::int64_t length, std::int64_t to);
    std::int64_t size() const;
    std::optional<char> at(std::int64_t k) const;
};
```

```cpp
Document doc;
doc.insert(0, "abcd");
doc.copy(1, 2, 4);   // "abcdbc"
doc.insert(1, "X");  // "aXbcdbc"
doc.at(1);           // 'X'
doc.at(5);           // 'b'
```

The documents are small: a few thousand characters. Some of the details are missing. Which ones do you need?
