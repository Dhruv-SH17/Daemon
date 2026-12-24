// Marks the notes that a user made while reading a debugging exercise's code.
// A finding is { title, kind, lines: [[first, last], ...], why }. A note is { line, text }.

export const KINDS = ['bug', 'race', 'slow', 'design'];
const NEAR = 1; // a note may be this many lines outside a finding, such as on the line that opens a loop
const isText = (v) => typeof v === 'string' && v.trim() !== '';

// Says what's wrong with a findings.json for code with `length` lines, or returns null.
export function findingsIssue(findings, length) {
  if (!Array.isArray(findings) || !findings.length) return 'findings.json must be a list of findings';
  for (const [i, f] of findings.entries()) {
    const at = `finding ${i + 1}`;
    if (!isText(f?.title) || !isText(f.why)) return `${at} needs a title and a why`;
    if (!KINDS.includes(f.kind)) return `${at} needs a kind: ${KINDS.join(', ')}`;
    if (!Array.isArray(f.lines) || !f.lines.length) return `${at} has no lines`;
    for (const range of f.lines) {
      if (!Array.isArray(range) || range.length !== 2 || !range.every(Number.isInteger) || range[0] < 1 || range[1] < range[0] || range[1] > length) return `${at} has a bad range of lines`;
    }
  }
  return null;
}

// A finding is found if any note is at its lines. That shows where the user looked, not whether they were right.
export function markNotes(findings, notes) {
  const hits = (f, n) => f.lines.some(([first, last]) => n.line >= first - NEAR && n.line <= last + NEAR);
  return {
    findings: findings.map((f) => ({ ...f, found: notes.some((n) => hits(f, n)) })),
    notes: notes.map((n) => ({ ...n, matched: findings.some((f) => hits(f, n)) })),
  };
}
