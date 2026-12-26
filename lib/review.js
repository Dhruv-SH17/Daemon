// Spaced review. The schedule is worked out from the saved history each time, so nothing extra is stored.
// Days are local calendar days, so something due today is ready from midnight.

// Days until the next review, after each review in a row that went well.
const QUICK_GAPS = [3, 7, 16, 35, 90]; // checks and multiple choice questions
const DRILL_GAPS = [7, 21, 60, 150];
const MISSED_GAP = 1;
const STRUGGLED = 3; // a drill that needed this many failed submissions repeats the same gap
const QUICK_AT_ONCE = 20;
const DRILLS_AT_ONCE = 2;
const FORECAST_DAYS = 7;

export function daysAfter(at, days) {
  const d = new Date(at);
  d.setHours(0, 0, 0, 0);
  d.setDate(d.getDate() + days); // not a multiple of 24 hours when the clocks change
  return d.getTime();
}

const step = (gaps, level, at) => ({ level, due: daysAfter(at, gaps[level - 1]), missed: false });

// Returns null for something never answered. Getting it right before it's due changes nothing,
// since repeating an answer you've just seen says little about what you'll remember.
export function quickSchedule(attempts) {
  let s = null;
  for (const a of [...attempts].sort((x, y) => x.at - y.at)) {
    if (!a.correct) s = { level: 0, due: daysAfter(a.at, MISSED_GAP), missed: true };
    else if (!s) s = step(QUICK_GAPS, 1, a.at);
    else if (a.at >= s.due) s = step(QUICK_GAPS, Math.min(s.level + 1, QUICK_GAPS.length), a.at);
  }
  return s;
}

// Returns null for a drill that hasn't been solved: it's still being learnt, not reviewed.
export function drillSchedule(submissions) {
  let s = null, failed = 0;
  for (const x of submissions) {
    if (x.status !== 'accepted') {
      if (x.status === 'failed') failed++;
      continue;
    }
    if (!s) s = step(DRILL_GAPS, 1, x.at);
    else if (x.at >= s.due) s = step(DRILL_GAPS, failed >= STRUGGLED ? s.level : Math.min(s.level + 1, DRILL_GAPS.length), x.at);
    failed = 0;
  }
  return s;
}

// What's due from `entries`, a list of { schedule, ...item }: the ones last answered wrongly, then the longest overdue.
export function plan(entries, now = Date.now()) {
  const tomorrow = daysAfter(now, 1);
  const known = entries.filter((e) => e.schedule);
  const due = known.filter((e) => e.schedule.due < tomorrow)
    .sort((a, b) => b.schedule.missed - a.schedule.missed || a.schedule.due - b.schedule.due);
  const custom = due.filter((e) => e.type === 'custom'); // never limited, since the user chose the day
  const quick = due.filter((e) => e.type !== 'drill' && e.type !== 'custom'), drills = due.filter((e) => e.type === 'drill');
  return {
    quickDue: quick.length, drillsDue: drills.length, customDue: custom.length, missedDue: quick.filter((e) => e.schedule.missed).length, tracked: known.length,
    quick: quick.slice(0, QUICK_AT_ONCE), drills: drills.slice(0, DRILLS_AT_ONCE), custom,
    forecast: Array.from({ length: FORECAST_DAYS }, (_, i) => {
      const from = daysAfter(now, i + 1), to = daysAfter(now, i + 2);
      return { day: from, count: known.filter((e) => e.schedule.due >= from && e.schedule.due < to).length };
    }),
  };
}
