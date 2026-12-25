SELECT order_id, placed_at, qty
FROM orders
WHERE client = 'ACME'
  AND strftime('%Y-%m', placed_at) = '2026-01'
ORDER BY placed_at, order_id;
