SELECT o.order_id, sum(f.qty) AS filled, o.qty - sum(f.qty) AS remaining
FROM orders AS o
JOIN fills AS f ON f.order_id = o.order_id
GROUP BY o.order_id, o.qty
HAVING sum(f.qty) < o.qty
ORDER BY o.order_id;
