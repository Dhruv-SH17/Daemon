WITH order_totals AS (   -- one row for each of the day's orders
    SELECT o.order_id, o.trader_id, o.qty,
           coalesce(sum(f.qty), 0)           AS filled,
           coalesce(sum(f.price * f.qty), 0) AS notional
    FROM orders AS o
    LEFT JOIN fills AS f ON f.order_id = o.order_id
    WHERE o.placed_at >= '2026-01-05' AND o.placed_at < '2026-01-06'
    GROUP BY o.order_id, o.trader_id, o.qty
), trader_totals AS (    -- one row for every trader
    SELECT t.desk, t.name,
           count(o.order_id)                       AS orders,
           count(CASE WHEN o.filled = o.qty THEN 1 END) AS complete,
           coalesce(sum(o.qty), 0)                 AS ordered,
           coalesce(sum(o.filled), 0)              AS filled,
           coalesce(sum(o.notional), 0)            AS notional
    FROM traders AS t
    LEFT JOIN order_totals AS o ON o.trader_id = t.trader_id
    GROUP BY t.trader_id, t.desk, t.name
), ranked AS (
    SELECT *, row_number() OVER (PARTITION BY desk ORDER BY notional DESC, name) AS place
    FROM trader_totals
)
SELECT desk,
       sum(orders)                                     AS orders,
       sum(complete)                                   AS complete,
       1.0 * sum(filled) / nullif(sum(ordered), 0)     AS fill_rate,
       sum(notional)                                   AS notional,
       max(CASE WHEN place = 1 AND notional > 0 THEN name END) AS top_trader
FROM ranked
GROUP BY desk
ORDER BY notional DESC, desk;
