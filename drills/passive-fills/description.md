## Task

A backtest places a buy order and calls it filled as soon as something trades at its price. In a real market there's a queue. Work out what a resting **buy** order would really have got.

```python
def passive_fills(price: int, quantity: int, ahead: int,
                  trade_prices: np.ndarray, trade_sizes: np.ndarray) -> np.ndarray:
```

Your order for `quantity` shares rests at `price`, behind `ahead` shares that were there first. The two arrays are the trades that happened next, in order. Prices are in whole ticks.

## Requirements

Return an `int64` array with the shares that you buy in each trade:

- A trade **above** your price does nothing.
- A trade **at** your price fills the shares ahead of you first. What's left of it goes to you, up to what you still need.
- A trade **below** your price means that every order at your price has gone. You buy all that you still need, whatever that trade's size.
- Shares ahead of you never cancel. This is the cautious assumption.
- `quantity` and all trade sizes are at least 1, and `ahead` is at least 0. The arrays are `int64`, have the same length, and may be empty. Don't change them.

## Example

```python
passive_fills(100, 50, 200,
              np.array([101, 100, 100, 101, 100, 99]),
              np.array([ 80, 150,  70,  10,  10,  5]))
# [0, 0, 20, 0, 10, 20]
```

The second trade leaves 50 ahead of you. The third fills those, and then 20 of yours. The last one goes through your price, so you get the remaining 20.
