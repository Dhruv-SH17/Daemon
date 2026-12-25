WITH r AS (SELECT *, sum(qty) OVER w - qty AS a, sum(qty) OVER w AS z FROM fills WINDOW w AS (PARTITION BY symbol, side ORDER BY fill_id))
SELECT s.symbol, s.fill_id AS sell_id, b.fill_id AS buy_id, min(s.z, b.z) - max(s.a, b.a) AS qty,
       (min(s.z, b.z) - max(s.a, b.a)) * (s.price - b.price) AS pnl
FROM r AS s JOIN r AS b ON b.symbol = s.symbol AND b.a <= s.z AND s.a <= b.z
WHERE s.side = 'S' AND b.side = 'B' ORDER BY sell_id, buy_id;
