import { api, confirmDialog, plural, toast } from './util.js';

// Where an interview comes on the roadmap, and whether it's time to take it. `i` comes from the server's roadmapInterviews().
export const readiness = (i) => (i.done ? 'Taken' : i.left ? `${plural(i.left, 'lesson')} to go first` : 'Ready to take');

// Starts an interview. Asks first if lessons that come before it on the roadmap are left.
export async function startInterview({ type, id, title }, placed, navigate) {
  if (placed?.left) {
    const ok = await confirmDialog({
      title: `Start ${title} early?`, action: 'Start anyway',
      text: `On the roadmap it comes after ${plural(placed.total, 'lesson')}, and ${placed.left} of them still ${placed.left === 1 ? 'has' : 'have'} checks to get right.`,
    });
    if (!ok) return;
  }
  try {
    const { id: attempt } = await (type === 'mock' ? api('POST', '/api/mocks', { kind: id }) : api('POST', '/api/interviews', { slug: id }));
    navigate(type === 'mock' ? `/mock/${attempt}` : `/mock/changing/${attempt}`);
  } catch (e) {
    toast(e.message);
  }
}
