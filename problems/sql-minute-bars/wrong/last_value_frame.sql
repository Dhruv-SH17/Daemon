WITH RECURSIVE minutes (minute) AS (
    SELECT first_minute FROM session UNION ALL SELECT minute + 1 FROM minutes WHERE minute < (SELECT last_minute FROM session)
), o AS (
    SELECT symbol, ts / 60 AS minute, price, size, first_value(price) OVER w AS open, last_value(price) OVER w AS close
    FROM trades WHERE ts / 60 BETWEEN (SELECT first_minute FROM session) AND (SELECT last_minute FROM session)
    WINDOW w AS (PARTITION BY symbol, ts / 60 ORDER BY ts, trade_id)
), bars AS (SELECT symbol, minute, min(open) AS open, max(price) AS high, min(price) AS low, min(close) AS close, sum(size) AS volume FROM o GROUP BY symbol, minute),
f AS (SELECT s.symbol, m.minute, b.open, b.high, b.low, b.close, b.volume, count(b.close) OVER (PARTITION BY s.symbol ORDER BY m.minute) AS bar
      FROM (SELECT symbol, min(minute) AS first_bar FROM bars GROUP BY symbol) AS s JOIN minutes AS m ON m.minute >= s.first_bar
      LEFT JOIN bars AS b ON b.symbol = s.symbol AND b.minute = m.minute),
c AS (SELECT *, first_value(close) OVER (PARTITION BY symbol, bar ORDER BY minute) AS l FROM f)
SELECT symbol, minute, coalesce(open, l) AS open, coalesce(high, l) AS high, coalesce(low, l) AS low, l AS close, coalesce(volume, 0) AS volume
FROM c ORDER BY symbol, minute;
