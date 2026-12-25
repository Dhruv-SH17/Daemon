SELECT o.order_id,
       coalesce(sum(f.qty), 0)         AS filled,
       o.qty - coalesce(sum(f.qty), 0) AS remaining
FROM orders AS o
LEFT JOIN fills AS f ON f.order_id = o.order_id
GROUP BY o.order_id, o.qty
HAVING coalesce(sum(f.qty), 0) < o.qty
ORDER BY o.order_id;
