WITH p AS (SELECT feed, ts, lag(ts) OVER (PARTITION BY feed ORDER BY ts) AS previous FROM heartbeats),
n AS (SELECT feed, ts, sum(CASE WHEN previous IS NULL OR ts - previous >= 10 THEN 1 ELSE 0 END) OVER (PARTITION BY feed ORDER BY ts) AS session FROM p),
s AS (SELECT feed, session, min(ts) AS started, max(ts) AS ended, count(*) AS beats FROM n GROUP BY feed, session)
SELECT *, started - lag(ended) OVER (PARTITION BY feed ORDER BY session) AS down_before FROM s ORDER BY feed, session;
