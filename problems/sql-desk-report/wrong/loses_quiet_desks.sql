WITH order_totals AS (
    SELECT o.order_id, o.trader_id, o.qty, coalesce(sum(f.qty), 0) AS filled, coalesce(sum(f.price * f.qty), 0) AS notional
    FROM orders AS o LEFT JOIN fills AS f ON f.order_id = o.order_id
    WHERE date(o.placed_at) = '2026-01-05' GROUP BY o.order_id
), trader_totals AS (
    SELECT t.desk, t.name, count(*) AS orders, sum(o.filled = o.qty) AS complete, sum(o.qty) AS ordered, sum(o.filled) AS filled, sum(o.notional) AS notional
    FROM traders AS t JOIN order_totals AS o ON o.trader_id = t.trader_id GROUP BY t.trader_id
), ranked AS (SELECT *, row_number() OVER (PARTITION BY desk ORDER BY notional DESC, name) AS place FROM trader_totals)
SELECT desk, sum(orders) AS orders, sum(complete) AS complete, 1.0 * sum(filled) / sum(ordered) AS fill_rate,
       sum(notional) AS notional, max(CASE WHEN place = 1 AND notional > 0 THEN name END) AS top_trader
FROM ranked GROUP BY desk ORDER BY notional DESC, desk;
