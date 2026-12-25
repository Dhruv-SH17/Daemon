CREATE TABLE orders (
    order_id    INTEGER PRIMARY KEY,
    client      TEXT    NOT NULL,
    client_ref  TEXT    NOT NULL,
    side        TEXT    NOT NULL CHECK (side IN ('B', 'S')),
    qty         INTEGER NOT NULL CHECK (qty > 0),
    limit_price REAL             CHECK (limit_price > 0),
    UNIQUE (client, client_ref)
) STRICT;

CREATE TABLE fills (
    fill_id  INTEGER PRIMARY KEY,
    order_id INTEGER NOT NULL REFERENCES orders (order_id),
    qty      INTEGER NOT NULL CHECK (qty > 0),
    price    REAL    NOT NULL CHECK (price > 0)
) STRICT;
