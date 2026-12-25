WITH RECURSIVE minutes (minute) AS (
    SELECT first_minute FROM session
    UNION ALL
    SELECT minute + 1 FROM minutes WHERE minute < (SELECT last_minute FROM session)
), ordered AS (
    SELECT symbol, ts / 60 AS minute, price, size,
           first_value(price) OVER (PARTITION BY symbol, ts / 60 ORDER BY ts, trade_id)           AS open,
           first_value(price) OVER (PARTITION BY symbol, ts / 60 ORDER BY ts DESC, trade_id DESC) AS close
    FROM trades
    WHERE ts / 60 BETWEEN (SELECT first_minute FROM session) AND (SELECT last_minute FROM session)
), bars AS (       -- minutes with trades
    SELECT symbol, minute, min(open) AS open, max(price) AS high, min(price) AS low, min(close) AS close, sum(size) AS volume
    FROM ordered
    GROUP BY symbol, minute
), starts AS (
    SELECT symbol, min(minute) AS first_bar FROM bars GROUP BY symbol
), filled AS (     -- every minute, with the number of real bars so far
    SELECT s.symbol, m.minute, b.open, b.high, b.low, b.close, b.volume,
           count(b.close) OVER (PARTITION BY s.symbol ORDER BY m.minute) AS bar
    FROM starts AS s
    JOIN minutes AS m ON m.minute >= s.first_bar
    LEFT JOIN bars AS b ON b.symbol = s.symbol AND b.minute = m.minute
), carried AS (    -- each bar number has one real close, on its first row
    SELECT *, first_value(close) OVER (PARTITION BY symbol, bar ORDER BY minute) AS last_close
    FROM filled
)
SELECT symbol, minute,
       coalesce(open, last_close)  AS open,
       coalesce(high, last_close)  AS high,
       coalesce(low, last_close)   AS low,
       last_close                  AS close,
       coalesce(volume, 0)         AS volume
FROM carried
ORDER BY symbol, minute;
