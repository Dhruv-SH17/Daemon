import { api, confirmDialog, plural, toast } from './util.js';

// Where an interview comes on the roadmap, and whether it's time to take it. `i` comes from the server's roadmapInterviews().
export const readiness = (i) => (i.done ? (i.type === 'puzzle' ? 'Done' : 'Taken') : i.left ? `${plural(i.left, 'lesson')} to go first` : i.type === 'puzzle' ? 'Ready to try' : 'Ready to take');

// Starts an interview or a puzzle. Asks first if lessons that come before it on the roadmap are left. `how` has a puzzle's `timed` and `claude`.
export async function startInterview({ type, id, title }, placed, navigate, how = {}) {
  if (placed?.left) {
    const ok = await confirmDialog({
      title: `Start ${title} early?`, action: 'Start anyway',
      text: `${type === 'puzzle' ? 'It uses what you learn in' : 'On the roadmap it comes after'} ${plural(placed.total, 'lesson')}, and ${placed.left} of them still ${placed.left === 1 ? 'has' : 'have'} checks to get right.`,
    });
    if (!ok) return;
  }
  try {
    if (type === 'puzzle') {
      const { id: attempt } = await api('POST', '/api/puzzles', { slug: id, ...how });
      return navigate(`/puzzles/${attempt}${how.claude ? '?claude' : ''}`);
    }
    const { id: attempt } = await (type === 'mock' ? api('POST', '/api/mocks', { kind: id }) : api('POST', '/api/interviews', { slug: id }));
    navigate(type === 'mock' ? `/mock/${attempt}` : `/mock/changing/${attempt}`);
  } catch (e) {
    toast(e.message);
  }
}
