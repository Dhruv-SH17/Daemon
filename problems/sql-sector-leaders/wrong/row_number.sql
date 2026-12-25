WITH p AS (SELECT symbol, day, close, lag(close) OVER (PARTITION BY symbol ORDER BY day) AS previous FROM closes),
r AS (SELECT p.day, coalesce(s.sector, 'Unknown') AS sector, p.symbol, p.close / p.previous - 1 AS ret
      FROM p LEFT JOIN symbols AS s ON s.symbol = p.symbol WHERE p.previous IS NOT NULL),
k AS (SELECT *, row_number() OVER (PARTITION BY day, sector ORDER BY ret DESC, symbol) AS place FROM r)
SELECT day, sector, place, symbol, ret FROM k WHERE place <= 2 ORDER BY day, sector, place, symbol;
