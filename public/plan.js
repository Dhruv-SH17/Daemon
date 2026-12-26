import { api, h, plural, toast } from './util.js';

const TYPES = { lesson: 'Lesson', again: 'Read again', questions: 'Questions', drill: 'Drill', problem: 'Problem', debugging: 'Debugging', project: 'Project', puzzle: 'Puzzle', interview: 'Interview' };
const day = (at) => new Date(at).toLocaleDateString('en-GB', { weekday: 'long', day: 'numeric', month: 'long' });
const local = (d) => `${d.getFullYear()}-${String(d.getMonth() + 1).padStart(2, '0')}-${String(d.getDate()).padStart(2, '0')}`;
const time = (minutes) => (minutes < 60 ? `${minutes} min` : `${Math.floor(minutes / 60)} h${minutes % 60 ? ` ${minutes % 60} min` : ''}`);
const total = (items) => items.reduce((sum, i) => sum + i.minutes, 0);

const list = (items) => h('ul', { class: 'plan-items' }, items.map((i) => h('li', {},
  h('span', { class: 'label' }, TYPES[i.type]), h('span', {}, h('a', { href: i.href }, i.title), [i.asked && 'you were asked about this', i.begun && 'carry on', i.more && 'part of it'].filter(Boolean).map((note) => h('span', { class: 'muted' }, `, ${note}`))),
  h('span', { class: 'num' }, time(i.minutes)))));

// The user's interview date, and what to do each day until then. `plan` is null until there's a date.
export function planSection(plan) {
  const el = h('section', { class: 'plan', 'aria-label': 'Your interview' });

  async function save(body) {
    try {
      ({ plan } = await api('PUT', '/api/plan', body));
      draw();
      el.querySelector('a, button')?.focus();
    } catch (e) {
      toast(e.message);
    }
  }

  function form(cancel) {
    const date = h('input', { type: 'date', required: true, min: local(new Date()), value: plan?.days >= 0 ? plan.date : null });
    const hours = h('input', { type: 'number', required: true, min: 0.5, max: 16, step: 0.5, value: plan?.hours ?? 2 });
    return h('form', { class: 'plan-form', onsubmit: (e) => { e.preventDefault(); save({ date: date.value, hours: Number(hours.value) }); } },
      h('label', { class: 'field' }, h('span', {}, 'Interview date'), date),
      h('label', { class: 'field' }, h('span', {}, 'Hours a day'), hours),
      h('button', { type: 'submit', class: 'primary' }, plan?.days >= 0 ? 'Save' : 'Make a plan'),
      plan && h('button', { type: 'button', onclick: () => save({ date: null }) }, 'Remove the date'),
      cancel && h('button', { type: 'button', class: 'quiet', onclick: cancel }, 'Cancel'));
  }

  function today() {
    const { review, doneMinutes } = plan;
    const due = review.questions + review.drills + review.custom;
    if (!plan.days) {
      return [h('p', {}, "It's today. Don't start anything new: ", h('a', { href: '/wrong' }, 'go over your wrong answers'), ' and ', h('a', { href: '/mock/stories' }, 'your stories'), '. Good luck!')];
    }
    return [
      h('h3', {}, 'Today', h('span', { class: 'muted' }, [total(plan.today) + review.minutes > 0 && ` about ${time(Math.round((total(plan.today) + review.minutes) / 5) * 5)} to do`, doneMinutes >= 5 && `${time(doneMinutes)} done`].filter(Boolean).join(', '))),
      h('ul', { class: 'plan-items' }, due > 0 && h('li', {}, h('span', { class: 'label' }, 'Review'),
        h('a', { href: '/review' }, new Intl.ListFormat('en-GB').format([review.questions && plural(review.questions, 'question'), review.drills && plural(review.drills, 'drill'), review.custom && plural(review.custom, 'coding problem')].filter(Boolean))), h('span', { class: 'num' }, time(review.minutes))),
      ...list(plan.today).children),
      !plan.today.length && plan.next && h('p', {}, due ? "That's all there's time for today. " : "That's today's time done. ", 'If you want to carry on, the next thing is ', h('a', { href: plan.next.href }, plan.next.title), '.'),
      !plan.today.length && !plan.next && h('p', {}, plan.leftOut.length ? 'There\'s no time for anything new. Go over your wrong answers and your stories.' : "You've done everything in the plan."),
    ];
  }

  function draw() {
    if (!plan || plan.days < 0) {
      el.replaceChildren(h('h2', {}, plan ? 'When is your next interview?' : 'When is your interview?'),
        h('p', { class: 'muted' }, 'Set the date and how long you can study each day. The site picks the topics most likely to come up that you have time to learn properly, and tells you what to do each day.'), form());
      return;
    }
    const { counts, leftOut, schedule } = plan;
    const parts = Object.entries(counts).filter(([, n]) => n).map(([k, n]) => plural(n, k.slice(0, -1)));
    const head = h('div', { class: 'title-row' },
      h('h2', {}, `Interview ${plan.days ? `in ${plural(plan.days, 'day')}` : 'today'}`),
      h('button', { type: 'button', class: 'quiet', onclick: () => { head.replaceWith(h('h2', {}, 'Your interview'), form(draw)); el.querySelector('input').focus(); } }, 'Change'));
    el.replaceChildren(...[head,
      plan.days > 0 && h('p', { class: 'muted' }, `${day(new Date(`${plan.date}T12:00`))}, studying ${plan.hours === 1 ? 'an hour' : `${plan.hours} hours`} a day. `,
        parts.length > 0 && `The plan has ${new Intl.ListFormat('en-GB').format(parts)}. `, 'The times are for learning each topic for the first time, and a quarter of each day after today is kept free for reviews and for what takes longer. It changes as you work, so nothing piles up if you miss a day.'),
      ...today(),
      schedule.length > 0 && h('details', {}, h('summary', {}, 'The days after'), schedule.map((s) => [h('h3', {}, day(s.at), !s.light && h('span', { class: 'muted' }, ` ${time(total(s.items))}`)),
        s.light ? h('p', {}, 'Nothing new. Go over ', h('a', { href: '/wrong' }, 'your wrong answers'), ', ', h('a', { href: '/mock/stories' }, 'your stories'), ' and your notes, then rest.') : list(s.items)])),
      leftOut.length > 0 && h('details', {}, h('summary', {}, `What there isn't time for (about ${plural(plan.hoursShort, 'hour')})`), h('p', { class: 'muted' }, 'The likeliest to come up are first. More hours a day would bring some of these in.'),
        leftOut.map((g) => [h('h3', {}, g.title), list(g.items)])),
      !leftOut.length && plan.days > 0 && h('p', { class: 'good' }, "There's time for the whole roadmap."),
    ].flat().filter(Boolean));
  }
  draw();
  return el;
}
