It turns out that people love copying. They select the whole document, paste it at the end, and do it again. And again.

After sixty rounds of that, the document has **about 10^18 characters**. No computer can hold it. But they only made sixty edits, and all they ever ask is which character is at one position.

```cpp
Document doc;
doc.insert(0, "abc");
for (int i = 0; i < 58; ++i) doc.copy(0, doc.size(), doc.size());
doc.size();                           // 864691128455135232
doc.at(864'691'128'455'135'231);      // 'c'
```

The interface stays the same. Make it work.
