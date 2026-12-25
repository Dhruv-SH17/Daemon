## Task

A vendor's library calls you through its own interface. Your order book expects yours. Write an **adapter** between them.

```cpp
struct VendorListener {  // from the vendor's header
    virtual ~VendorListener() = default;
    virtual void on_level(const char* symbol, char side, double price, int size) = 0;
};

enum class Side { bid, ask };
struct BookSink {        // yours
    virtual ~BookSink() = default;
    virtual void set(std::string_view symbol, Side side, std::int64_t cents, std::int64_t size) = 0;
    virtual void remove(std::string_view symbol, Side side, std::int64_t cents) = 0;
};

class VendorAdapter : public VendorListener {
public:
    explicit VendorAdapter(BookSink& sink);
    void on_level(const char* symbol, char side, double price, int size) override;
    std::int64_t dropped() const;  // messages that were ignored
};
```

## Requirements

- `side` is `'B'` for a bid and `'S'` or `'s'` for an ask. The vendor sends both.
- `price` is in dollars and always means a whole number of cents, but is a `double`, so 1.15 may be slightly less than 1.15. Convert it to the cents that it means. Prices can be negative, and are below 10^9 in size.
- A `size` of 0 means that the level has gone: call `remove`. Above 0, call `set`.
- Ignore a message with any other side, a negative size, or a null or empty symbol. Add one to `dropped` for each.

## Example

```cpp
VendorAdapter adapter(book);
adapter.on_level("ABC", 'B', 1.15, 200);  // book.set("ABC", Side::bid, 115, 200)
adapter.on_level("ABC", 'B', 1.15, 0);    // book.remove("ABC", Side::bid, 115)
```
