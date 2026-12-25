## Task

`QuoteBoard` passes its own simple test in a release build, then prints rubbish in production. Two of its functions return a view that refers to something already destroyed. Fix them.

```cpp
struct Quote { std::string symbol; long bid; long ask; };

class QuoteBoard {
public:
    void add(Quote q);
    auto with_bid_above(long limit) const;    // the quotes, in the order they were added
    auto symbols_by_spread() const;           // the symbols, narrowest spread first
    auto spreads() const;                     // ask minus bid, in the order they were added
};
```

## Requirements

- All three functions still return a range that can be read after the call, for as long as the board exists and isn't changed.
- Quotes with equal spreads stay in the order they were added.
- `with_bid_above` and `spreads` don't copy any quotes.

## Example

```cpp
QuoteBoard board;
board.add({"AAPL", 100, 103});
board.add({"MSFT", 200, 201});
for (const std::string& s : board.symbols_by_spread()) std::cout << s << ' ';   // MSFT AAPL
```
