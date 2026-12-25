WITH trader_totals AS (
    SELECT t.desk, t.name, count(DISTINCT o.order_id) AS orders,
           coalesce(sum(o.qty), 0) AS ordered, coalesce(sum(f.qty), 0) AS filled, coalesce(sum(f.price * f.qty), 0) AS notional,
           (SELECT count(*) FROM orders AS x WHERE x.trader_id = t.trader_id AND date(x.placed_at) = '2026-01-05'
              AND x.qty = (SELECT sum(qty) FROM fills WHERE order_id = x.order_id)) AS complete
    FROM traders AS t
    LEFT JOIN orders AS o ON o.trader_id = t.trader_id AND date(o.placed_at) = '2026-01-05'
    LEFT JOIN fills AS f ON f.order_id = o.order_id
    GROUP BY t.trader_id
), ranked AS (SELECT *, row_number() OVER (PARTITION BY desk ORDER BY notional DESC, name) AS place FROM trader_totals)
SELECT desk, sum(orders) AS orders, sum(complete) AS complete, 1.0 * sum(filled) / nullif(sum(ordered), 0) AS fill_rate,
       sum(notional) AS notional, max(CASE WHEN place = 1 AND notional > 0 THEN name END) AS top_trader
FROM ranked GROUP BY desk ORDER BY notional DESC, desk;
