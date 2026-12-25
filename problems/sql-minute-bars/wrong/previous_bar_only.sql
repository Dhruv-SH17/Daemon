WITH RECURSIVE minutes (minute) AS (
    SELECT first_minute FROM session UNION ALL SELECT minute + 1 FROM minutes WHERE minute < (SELECT last_minute FROM session)
), o AS (
    SELECT symbol, ts / 60 AS minute, price, size,
           first_value(price) OVER (PARTITION BY symbol, ts / 60 ORDER BY ts, trade_id) AS open,
           first_value(price) OVER (PARTITION BY symbol, ts / 60 ORDER BY ts DESC, trade_id DESC) AS close
    FROM trades WHERE ts / 60 BETWEEN (SELECT first_minute FROM session) AND (SELECT last_minute FROM session)
), bars AS (SELECT symbol, minute, min(open) AS open, max(price) AS high, min(price) AS low, min(close) AS close, sum(size) AS volume FROM o GROUP BY symbol, minute),
f AS (SELECT s.symbol, m.minute, b.open, b.high, b.low, b.close, b.volume, lag(b.close) OVER (PARTITION BY s.symbol ORDER BY m.minute) AS l
      FROM (SELECT symbol, min(minute) AS first_bar FROM bars GROUP BY symbol) AS s JOIN minutes AS m ON m.minute >= s.first_bar
      LEFT JOIN bars AS b ON b.symbol = s.symbol AND b.minute = m.minute)
SELECT symbol, minute, coalesce(open, l) AS open, coalesce(high, l) AS high, coalesce(low, l) AS low, coalesce(close, l) AS close, coalesce(volume, 0) AS volume
FROM f ORDER BY symbol, minute;
