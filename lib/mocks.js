// Timed mock interviews. Each is saved in progress.json as
// { id, kind, startedAt, minutes, finishedAt, items: [{ type, id, answer?, result? }] }.
// Questions and checks are marked only when it ends. Code is judged as usual, and the best submission counts.

const SYSTEMS = ['cpp', 'hardware', 'concurrency', 'os', 'networking'];
const CODING = ['algorithms', 'data-structures', 'trading'];
export const KINDS = {
  coding: {
    title: 'Coding screen', summary: 'Two short exercises and one full problem on algorithms and data structures.',
    parts: [{ type: 'drill', count: 2, tracks: ['algorithms'] }, { type: 'problem', count: 1, topics: CODING, longest: 45 }],
  },
  systems: {
    title: 'C++ and systems', summary: 'Ten questions, then two exercises on C++, hardware, concurrency, Linux or networking.',
    parts: [{ type: 'question', count: 10 }, { type: 'drill', count: 2, tracks: SYSTEMS }],
  },
  maths: {
    title: 'Probability', summary: 'Ten probability and expected value questions with typed answers.',
    parts: [{ type: 'check', count: 10, tracks: ['probability'] }],
  },
  research: {
    title: 'Statistics and research', summary: 'Ten questions on regression, time series, overfitting and backtests.',
    parts: [{ type: 'check', count: 10, tracks: ['statistics'] }],
  },
  full: {
    title: 'Full interview', summary: 'Five probability questions, eight on C++ and systems, a short exercise and a full problem.',
    parts: [{ type: 'check', count: 5, tracks: ['probability'] }, { type: 'question', count: 8 },
      { type: 'drill', count: 1, tracks: ['algorithms', ...SYSTEMS] }, { type: 'problem', count: 1, longest: 60 }],
  },
};
export const MINUTES = { question: 1.5, check: 2.5 };
const isCode = (item) => item.type === 'drill' || item.type === 'problem';
const deadline = (m) => m.startedAt + m.minutes * 60_000;

export function createMocks({ content, store, fail, views }) {
  async function library() {
    const [{ tracks }, drills, problems, questions] = await Promise.all([content.lessons(), content.drills(), content.problems(), content.questions()]);
    const lessons = tracks.flatMap((t) => t.lessons.map((l) => ({ ...l, track: t.id })));
    return {
      lessons, drill: drills.list, problem: problems.list, question: questions.list, check: lessons.flatMap((l) => l.checks),
      find(type, id) { return this[type].find((x) => (x.slug ?? x.id) === id); },
    };
  }

  // Code is always in C++. Questions and checks have no language.
  function pick(lib, part, data) {
    const inTracks = part.tracks && new Set(lib.lessons.filter((l) => part.tracks.includes(l.track))
      .flatMap((l) => (part.type === 'drill' ? l.drills : l.checks.map((c) => c.id))));
    const seen = { drill: data.drills, problem: data.problems, question: data.mcq, check: data.checks }[part.type] ?? {};
    return lib[part.type]
      .filter((x) => (!inTracks || inTracks.has(x.slug ?? x.id)) && (!part.topics || x.topics.some((t) => part.topics.includes(t)))
        && (!part.longest || (x.estimatedMinutes ?? 0) <= part.longest) && ['cpp', undefined].includes(x.language))
      .map((x) => ({ x, rank: Math.random() + (Object.hasOwn(seen, x.slug ?? x.id) ? 1 : 0) })) // new material first
      .sort((a, b) => a.rank - b.rank).slice(0, part.count)
      .map(({ x }) => ({ type: part.type, id: x.slug ?? x.id }));
  }

  const byId = (data, id) => (data.mocks ?? []).find((m) => String(m.id) === String(id)) ?? fail(404, 'No such interview');

  // Marks everything and adds the answers to the usual history, so mistakes reach "Wrong answers".
  function finish(data, mock, lib) {
    if (mock.finishedAt) return;
    mock.finishedAt = Math.min(Date.now(), deadline(mock));
    for (const item of mock.items) {
      if (isCode(item) || item.answer === undefined) continue;
      const source = lib.find(item.type, item.id);
      if (!source) continue;
      item.correct = views.isCorrect(source, item.answer);
      const all = item.type === 'question' ? data.mcq : (data.checks ??= {});
      (all[item.id] ??= { attempts: [] }).attempts.push({
        at: mock.finishedAt, correct: item.correct, [item.type === 'question' ? 'choice' : 'answer']: item.answer,
      });
    }
  }
  const finishExpired = (id, lib) => {
    const mock = byId(store.read(), id);
    if (!mock.finishedAt && Date.now() >= deadline(mock)) store.update((data) => finish(data, byId(data, id), lib));
  };

  const right = (item) => (isCode(item) ? item.result?.status === 'accepted' : item.correct === true);
  const summary = (m) => ({
    id: m.id, kind: m.kind, title: KINDS[m.kind]?.title ?? m.kind, startedAt: m.startedAt, minutes: m.minutes, deadline: deadline(m), finishedAt: m.finishedAt ?? null,
    questions: m.items.filter((i) => !isCode(i)).length, questionsRight: m.items.filter((i) => !isCode(i) && right(i)).length,
    exercises: m.items.filter(isCode).length, exercisesSolved: m.items.filter((i) => isCode(i) && right(i)).length,
  });

  function itemView(item, lib, over) {
    const source = lib.find(item.type, item.id);
    if (!source) return { type: item.type, missing: true };
    if (isCode(item)) {
      return {
        type: item.type, href: `/${item.type}s/${item.id}`, title: source.title, difficulty: source.difficulty,
        estimatedMinutes: source.estimatedMinutes, result: item.result ?? null,
      };
    }
    return {
      type: item.type, question: source.question, options: source.options?.map((o) => o.text) ?? null, unit: source.unit ?? '',
      answer: item.answer ?? null, ...(over && { correct: item.correct === true, result: views.answer(source) }),
    };
  }

  // Lessons that cover what went wrong, those with the most misses first.
  function revisit(mock, lib) {
    const missed = mock.items.filter((i) => !right(i));
    const field = { drill: 'drills', problem: 'problems', question: 'questions' };
    return lib.lessons.map((l) => ({
      slug: l.slug, title: l.title,
      misses: missed.filter((i) => (i.type === 'check' ? l.checks.some((c) => c.id === i.id) : l[field[i.type]].includes(i.id))).length,
    })).filter((l) => l.misses).sort((a, b) => b.misses - a.misses);
  }

  return {
    async list() {
      const lib = await library();
      for (const m of store.read().mocks ?? []) finishExpired(m.id, lib);
      return {
        kinds: Object.entries(KINDS).map(([id, { title, summary: text }]) => ({ id, title, summary: text })),
        mocks: (store.read().mocks ?? []).map(summary).reverse(),
      };
    },
    async start(kind) {
      if (!Object.hasOwn(KINDS, kind)) fail(400, 'No such kind of interview');
      const lib = await library();
      return store.update((data) => {
        const mocks = data.mocks ??= [];
        const active = mocks.find((m) => !m.finishedAt && Date.now() < deadline(m));
        if (active) fail(409, 'Finish the interview in progress first');
        const items = KINDS[kind].parts.flatMap((part) => pick(lib, part, data));
        if (!items.length) fail(409, 'There is nothing to ask in this interview yet');
        const total = items.reduce((sum, i) => sum + (MINUTES[i.type] ?? lib.find(i.type, i.id).estimatedMinutes ?? 20), 0);
        const mock = { id: (mocks.at(-1)?.id ?? 0) + 1, kind, startedAt: Date.now(), minutes: Math.ceil(total / 5) * 5, items };
        mocks.push(mock);
        return { id: mock.id };
      });
    },
    async get(id) {
      const lib = await library();
      finishExpired(id, lib);
      const mock = byId(store.read(), id);
      const over = Boolean(mock.finishedAt);
      return { ...summary(mock), items: mock.items.map((i) => itemView(i, lib, over)), ...(over && { revisit: revisit(mock, lib) }) };
    },
    async answer(id, { index, answer }) {
      const lib = await library();
      return store.update((data) => {
        const mock = byId(data, id);
        if (mock.finishedAt || Date.now() >= deadline(mock)) fail(409, "Time's up");
        const item = mock.items[index];
        const source = item && !isCode(item) && lib.find(item.type, item.id);
        if (!source) fail(400, 'No such question');
        item.answer = views.parseAnswer(source, answer);
        return { answer: item.answer };
      });
    },
    async finish(id) {
      const lib = await library();
      store.update((data) => finish(data, byId(data, id), lib));
      return {};
    },
    // Called with each submission made from an interview. `at` is when it was sent, not when judging ended.
    record(data, id, { type, slug, at, status, passed, total }) {
      const mock = (data.mocks ?? []).find((m) => String(m.id) === String(id));
      const item = mock?.items.find((i) => i.type === type && i.id === slug);
      if (!item || at > (mock.finishedAt ?? deadline(mock))) return false;
      const better = !item.result || status === 'accepted' || passed / (total || 1) > item.result.passed / (item.result.total || 1);
      if (better && item.result?.status !== 'accepted') item.result = { status, passed, total, at };
      return true;
    },
  };
}
