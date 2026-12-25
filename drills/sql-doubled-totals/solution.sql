WITH fill_totals AS (
    SELECT order_id, sum(price * qty) AS notional FROM fills GROUP BY order_id
), fee_totals AS (
    SELECT order_id, sum(amount) AS fees FROM fees GROUP BY order_id
)
SELECT o.trader,
       coalesce(sum(f.notional), 0) AS notional,
       coalesce(sum(e.fees), 0)     AS fees
FROM orders AS o
LEFT JOIN fill_totals AS f ON f.order_id = o.order_id
LEFT JOIN fee_totals  AS e ON e.order_id = o.order_id
GROUP BY o.trader
ORDER BY o.trader;
