// Which multiple choice topics are weak. It uses nothing from the browser, so scripts/overview.js can share it.
export const RECENT = 12; // latest answers per topic used to judge whether it's weak
export const WEAK_BELOW = 0.75;
const MIN_ANSWERS = 3;

// Accuracy over the latest answers in each topic, so old mistakes fade as the user improves.
export function topicStats(questions) {
  const topics = new Map();
  for (const q of questions) {
    if (!topics.has(q.topic)) topics.set(q.topic, { total: 0, answered: 0, attempts: [] });
    const t = topics.get(q.topic);
    t.total++;
    if (q.attempts.length) t.answered++;
    t.attempts.push(...q.attempts);
  }
  for (const t of topics.values()) {
    const recent = t.attempts.sort((a, b) => b.at - a.at).slice(0, RECENT);
    t.accuracy = recent.length ? recent.filter((a) => a.correct).length / recent.length : null;
    t.weak = recent.length >= MIN_ANSWERS && t.accuracy < WEAK_BELOW;
  }
  return topics;
}
