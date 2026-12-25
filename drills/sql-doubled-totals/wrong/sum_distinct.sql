SELECT o.trader,
       coalesce(sum(DISTINCT f.price * f.qty), 0) AS notional,
       coalesce(sum(DISTINCT e.amount), 0)        AS fees
FROM orders AS o
LEFT JOIN fills AS f ON f.order_id = o.order_id
LEFT JOIN fees  AS e ON e.order_id = o.order_id
GROUP BY o.trader
ORDER BY o.trader;
