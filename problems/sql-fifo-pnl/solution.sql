WITH ranges AS (   -- each fill covers shares first_share up to, but not including, end_share
    SELECT fill_id, symbol, side, price,
           sum(qty) OVER w - qty AS first_share,
           sum(qty) OVER w       AS end_share
    FROM fills
    WINDOW w AS (PARTITION BY symbol, side ORDER BY fill_id)
), matches AS (
    SELECT s.symbol, s.fill_id AS sell_id, b.fill_id AS buy_id,
           min(s.end_share, b.end_share) - max(s.first_share, b.first_share) AS qty,
           s.price - b.price AS gain
    FROM ranges AS s
    JOIN ranges AS b ON b.symbol = s.symbol
                    AND b.first_share < s.end_share
                    AND s.first_share < b.end_share
    WHERE s.side = 'S' AND b.side = 'B'
)
SELECT symbol, sell_id, buy_id, qty, qty * gain AS pnl
FROM matches
ORDER BY sell_id, buy_id;
