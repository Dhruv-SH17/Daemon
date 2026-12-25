SELECT t.trade_id, q.bid, q.ask, t.price - (q.bid + q.ask) / 2 AS from_mid
FROM trades AS t
LEFT JOIN quotes AS q
       ON q.quote_id = (
              SELECT x.quote_id
              FROM quotes AS x
              WHERE x.symbol = t.symbol AND x.ts <= t.ts
              ORDER BY x.ts DESC, x.quote_id DESC
              LIMIT 1
          )
      AND q.ts >= t.ts - 5000
ORDER BY t.trade_id;
