WITH with_previous AS (
    SELECT feed, ts, lag(ts) OVER (PARTITION BY feed ORDER BY ts) AS previous
    FROM heartbeats
), numbered AS (   -- a running count of the session starts gives every row its session
    SELECT feed, ts,
           sum(CASE WHEN previous IS NULL OR ts - previous > 10 THEN 1 ELSE 0 END)
               OVER (PARTITION BY feed ORDER BY ts) AS session
    FROM with_previous
), sessions AS (
    SELECT feed, session, min(ts) AS started, max(ts) AS ended, count(*) AS beats
    FROM numbered
    GROUP BY feed, session
)
SELECT feed, session, started, ended, beats,
       started - lag(ended) OVER (PARTITION BY feed ORDER BY session) AS down_before
FROM sessions
ORDER BY feed, session;
