SELECT symbol, bid, ask
FROM quotes
WHERE quote_id IN (SELECT max(quote_id) FROM quotes GROUP BY symbol)
ORDER BY symbol;
