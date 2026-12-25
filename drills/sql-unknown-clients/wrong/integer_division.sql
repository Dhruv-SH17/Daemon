SELECT count(*) AS orders, count(limit_price) AS priced, avg(limit_price) AS avg_limit,
       (count(*) - count(limit_price)) / count(*) AS market_share
FROM orders
WHERE client IS DISTINCT FROM 'ACME';
