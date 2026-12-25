SELECT fill_id,
       sum(CASE side WHEN 'B' THEN qty ELSE -qty END) OVER (PARTITION BY trader, symbol ORDER BY filled_at) AS position
FROM fills
ORDER BY fill_id;
