SELECT q.symbol, q.bid, q.ask
FROM quotes AS q
JOIN (SELECT symbol, max(ts) AS ts FROM quotes GROUP BY symbol) AS m ON m.symbol = q.symbol AND m.ts = q.ts
ORDER BY q.symbol;
