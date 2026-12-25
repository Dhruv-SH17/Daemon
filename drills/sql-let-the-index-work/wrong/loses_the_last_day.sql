SELECT order_id, placed_at, qty
FROM orders
WHERE client = 'ACME' AND placed_at BETWEEN '2026-01-01' AND '2026-01-31'
ORDER BY placed_at, order_id;
