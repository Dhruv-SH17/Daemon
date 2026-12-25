WITH n AS (SELECT feed, ts, dense_rank() OVER (PARTITION BY feed ORDER BY ts / 10) AS session FROM heartbeats),
s AS (SELECT feed, session, min(ts) AS started, max(ts) AS ended, count(*) AS beats FROM n GROUP BY feed, session)
SELECT *, started - lag(ended) OVER (PARTITION BY feed ORDER BY session) AS down_before FROM s ORDER BY feed, session;
