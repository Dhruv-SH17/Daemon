WITH ranked AS (
    SELECT symbol, bid, ask,
           row_number() OVER (PARTITION BY symbol ORDER BY ts DESC, quote_id DESC) AS n
    FROM quotes
)
SELECT symbol, bid, ask
FROM ranked
WHERE n = 1
ORDER BY symbol;
