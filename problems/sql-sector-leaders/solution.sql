WITH with_previous AS (
    SELECT symbol, day, close,
           lag(close) OVER (PARTITION BY symbol ORDER BY day) AS previous
    FROM closes
), returns AS (
    SELECT p.day, coalesce(s.sector, 'Unknown') AS sector, p.symbol, p.close / p.previous - 1 AS ret
    FROM with_previous AS p
    LEFT JOIN symbols AS s ON s.symbol = p.symbol
    WHERE p.previous IS NOT NULL
), ranked AS (
    SELECT *, rank() OVER (PARTITION BY day, sector ORDER BY ret DESC) AS place
    FROM returns
)
SELECT day, sector, place, symbol, ret
FROM ranked
WHERE place <= 2
ORDER BY day, sector, place, symbol;
