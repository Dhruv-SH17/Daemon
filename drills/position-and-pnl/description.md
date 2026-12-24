## Task

Track a trader's position in one instrument, and the profit and loss (**P&L**), as fills arrive.

```cpp
enum class Side { buy, sell };

class Position {
public:
    void on_fill(Side side, std::int64_t qty, double price);

    std::int64_t quantity() const;         // positive if long, negative if short
    double average_price() const;          // 0 if flat
    double realised() const;
    double unrealised(double mark) const;
};
```

## Definitions

- **Long** means that you own the instrument. **Short** means that you've sold what you don't own, and owe it. **Flat** means neither.
- The **average price** is what you paid per unit for the position that's open now, or received per unit if it's short.
- **Realised** P&L is locked in by trades that reduce the position. **Unrealised** P&L is what you would make by closing the rest at the price `mark`.

## Requirements

- A fill that adds to the position moves the average price: it becomes the average of the old and new units, weighted by quantity.
- A fill that reduces the position realises P&L on the units closed. The average price doesn't change.
- A fill can close the position and open one the other way. It then realises P&L on the units that it closes, and the rest open at the fill's price.
- When the position is flat, `average_price()` and `unrealised()` are 0. `realised()` keeps its total.
- `qty` is at least 1. There are no fees. The tests allow an error of 1e-6.

## Example

```cpp
Position p;
p.on_fill(Side::buy, 100, 10.0);
p.on_fill(Side::buy, 100, 12.0);   // long 200 at an average of 11
p.on_fill(Side::sell, 50, 13.0);   // realised 100
p.unrealised(12.0);                // 150
p.on_fill(Side::sell, 250, 10.0);  // closes 150 at a loss of 150, then short 100 at 10
p.realised();                      // -50
```
