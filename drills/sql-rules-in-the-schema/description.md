## Task

Several programs write orders and fills, and one of them has bugs. Create the tables so that the database itself refuses bad rows.

## Requirements

Create `orders` with these columns, in this order:

| Column | Holds | Rules |
|---|---|---|
| `order_id` | Integer | Primary key |
| `client` | Text | Required |
| `client_ref` | Text | Required. A client can't use the same one twice, but two clients can use the same one |
| `side` | Text | Required, `B` or `S` |
| `qty` | Integer | Required, above 0 |
| `limit_price` | Real | Above 0, or NULL for a market order |

Then `fills`:

| Column | Holds | Rules |
|---|---|---|
| `fill_id` | Integer | Primary key |
| `order_id` | Integer | Required, and must be the id of a row in `orders` |
| `qty` | Integer | Required, above 0 |
| `price` | Real | Required, above 0 |

- An order that has fills can't be deleted.
- Text that isn't a number must be refused in the integer and real columns.

The tests turn on foreign keys, which SQLite leaves off by default.
