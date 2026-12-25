// Marks quick checks and multiple choice questions. Used by the site and by lib/mcp.js.
// `fail(status, message)` must throw.
export function createAnswers(fail) {
  const checkAnswer = (c) => ({
    explanation: c.explanation,
    ...(c.options ? { correctIndex: c.options.findIndex((o) => o.correct === true), whys: c.options.map((o) => o.why ?? '') } : { answer: c.answer }),
  });

  // Accepts "0.375", "3/8", "37.5%" and "1,000".
  function parseNumber(text) {
    const m = /^([+-]?(?:\d+\.?\d*|\.\d+))(?:\/(\d+\.?\d*|\.\d+))?(%)?$/.exec(String(text).replace(/[\s,£$]/g, '').replace('−', '-'));
    const n = m ? Number(m[1]) / Number(m[2] ?? 1) / (m[3] ? 100 : 1) : NaN;
    return Number.isFinite(n) ? n : null;
  }
  // Without a `tolerance`, whole numbers must be exact and others within 0.5%.
  const closeEnough = (c, n) => Math.abs(n - c.answer) <= (c.tolerance ?? (Number.isInteger(c.answer) ? 0 : Math.abs(c.answer) * 0.005)) + 1e-9;

  // These also work for multiple choice questions, which always have options.
  function parseAnswer(c, answer) {
    if (c.options) {
      if (!Number.isInteger(answer) || !c.options[answer]) fail(400, 'answer must be the index of an option');
      return answer;
    }
    const value = parseNumber(answer);
    if (value === null) fail(400, 'Enter a number, such as 12, 0.375, 3/8 or 37.5%');
    return value;
  }
  const isCorrect = (c, value) => (c.options ? c.options[value]?.correct === true : closeEnough(c, value));

  return { checkAnswer, parseAnswer, isCorrect };
}
