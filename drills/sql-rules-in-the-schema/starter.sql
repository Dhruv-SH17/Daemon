CREATE TABLE orders (
    order_id    INTEGER PRIMARY KEY,
    client      TEXT,
    client_ref  TEXT,
    side        TEXT,
    qty         INTEGER,
    limit_price REAL
    -- TODO: the rules
);

CREATE TABLE fills (
    fill_id  INTEGER PRIMARY KEY,
    order_id INTEGER,
    qty      INTEGER,
    price    REAL
    -- TODO: the rules
);
