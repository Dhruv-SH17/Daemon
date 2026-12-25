SELECT symbol,
       count(*)                      AS trades,
       sum(size)                     AS volume,
       sum(price * size) / sum(size) AS vwap
FROM trades
WHERE traded_on = '2026-01-05'
GROUP BY symbol
HAVING sum(size) >= 1000
ORDER BY volume DESC, symbol;
