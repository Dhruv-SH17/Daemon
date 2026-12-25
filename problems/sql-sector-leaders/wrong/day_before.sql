WITH r AS (SELECT c.day, coalesce(s.sector, 'Unknown') AS sector, c.symbol, c.close / p.close - 1 AS ret
      FROM closes AS c JOIN closes AS p ON p.symbol = c.symbol AND p.day = date(c.day, '-1 day')
      LEFT JOIN symbols AS s ON s.symbol = c.symbol),
k AS (SELECT *, rank() OVER (PARTITION BY day, sector ORDER BY ret DESC) AS place FROM r)
SELECT day, sector, place, symbol, ret FROM k WHERE place <= 2 ORDER BY day, sector, place, symbol;
