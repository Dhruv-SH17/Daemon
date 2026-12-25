WITH c AS (SELECT symbol, sum(qty * price) / sum(qty) AS cost, min(fill_id) AS buy_id FROM fills WHERE side = 'B' GROUP BY symbol)
SELECT s.symbol, s.fill_id AS sell_id, c.buy_id, s.qty, s.qty * (s.price - c.cost) AS pnl
FROM fills AS s JOIN c ON c.symbol = s.symbol WHERE s.side = 'S' ORDER BY sell_id, c.buy_id;
