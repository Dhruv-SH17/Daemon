SELECT order_id, placed_at, qty
FROM orders
WHERE client = 'ACME' AND placed_at LIKE '2026-01-%'
ORDER BY placed_at, order_id;
