// Works out how far the user has got from the saved progress. Used by the site and by scripts/overview.js.

// Progress files from before lessons existed have no `drills` or `checks`.
export const own = (obj, key) => (obj && Object.hasOwn(obj, key) ? obj[key] : undefined);

export function problemProgress(p) {
  const subs = p?.submissions ?? [];
  return {
    status: subs.some((s) => s.status === 'accepted') ? 'solved' : p ? 'attempted' : 'new',
    lastAt: p?.lastAt ?? null,
    submissionCount: subs.length,
  };
}

// A lesson is done when every check was last answered correctly and every drill is solved.
export function lessonProgress(lesson, data) {
  const tried = lesson.checks.map((c) => own(data.checks, c.id)?.attempts.at(-1)).filter(Boolean);
  const right = tried.filter((a) => a.correct).length;
  const drills = lesson.drills.map((d) => problemProgress(own(data.drills, d)).status);
  const solved = drills.filter((s) => s === 'solved').length;
  const done = right === lesson.checks.length && solved === drills.length;
  return {
    status: done ? 'done' : tried.length || drills.some((s) => s !== 'new') ? 'started' : 'new',
    checksRight: right, checkCount: lesson.checks.length, drillsSolved: solved, drillCount: drills.length,
  };
}
