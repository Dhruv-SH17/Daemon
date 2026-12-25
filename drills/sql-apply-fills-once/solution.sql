BEGIN IMMEDIATE;

INSERT INTO positions (symbol, qty, updated_at)
SELECT symbol,
       sum(CASE side WHEN 'B' THEN qty ELSE -qty END),
       max(filled_at)
FROM new_fills
WHERE true
GROUP BY symbol
ON CONFLICT (symbol) DO UPDATE
SET qty        = positions.qty + excluded.qty,
    updated_at = excluded.updated_at;

DELETE FROM new_fills;

COMMIT;
