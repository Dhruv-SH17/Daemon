WITH pairs AS (
    SELECT channel, seq, lead(seq) OVER (PARTITION BY channel ORDER BY seq) AS next_seq
    FROM messages
)
SELECT channel, seq + 1 AS first_missing, next_seq - 1 AS last_missing
FROM pairs
WHERE next_seq > seq + 1
ORDER BY channel, first_missing;
