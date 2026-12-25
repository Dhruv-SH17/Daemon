WITH matched AS (
    SELECT t.trade_id, t.price, t.ts, q.ts AS quoted, q.bid, q.ask,
           row_number() OVER (PARTITION BY t.trade_id ORDER BY q.ts DESC, q.quote_id DESC) AS n
    FROM trades AS t LEFT JOIN quotes AS q ON q.symbol = t.symbol AND q.ts <= t.ts
)
SELECT trade_id, CASE WHEN quoted >= ts - 5000 THEN bid END AS bid, CASE WHEN quoted >= ts - 5000 THEN ask END AS ask,
       CASE WHEN quoted >= ts - 5000 THEN price - (bid + ask) / 2 END AS from_mid
FROM matched WHERE n = 1 ORDER BY trade_id;
