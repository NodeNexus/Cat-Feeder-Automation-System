// CatFeederAutomationSystem.ino: three meals, a top-up under 20%, six portions a day at most.
import { clamp, hhmm } from '../kit.js';
const PORTION_MS = 1000, TOP_UP_BELOW = 20, TOP_UP_GAP_S = 3600, MAX_FEEDS = 6, PORTION_PCT = 34;

export default {
  speed: 1,
  note: 'The clock runs one minute a second here. Lunch is due at 13:00.',
  controls: [
    { type: 'buttons', id: 'cat', label: 'The cat', items: [['bite', 'Eats a little'], ['all', 'Eats everything']] },
    { type: 'switch', id: 'sensor', label: 'Bowl sensor connected', value: true },
    { type: 'switch', id: 'internet', label: 'Internet time known', value: true },
  ],
  create: () => ({
    clock: 12 * 3600 + 50 * 60, day: 0, bowl: 58, level: NaN, feedsToday: 1, gateOpen: false, openedAt: 0,
    lastFeed: 'Last: 07:00, scheduled meal', lowReadings: 0, toppedUpAt: null, uptime: 0, nextCheck: 0, now: 0,
    meals: [{ minute: 420, enabled: true }, { minute: 780, enabled: true }, { minute: 1200, enabled: true }], servedOn: [0, -1, -1],
  }),
  step(s, c, dt, now) {
    s.now = now;
    s.clock += dt * 60;
    s.uptime += dt * 60;
    if (s.clock >= 86400) { s.clock -= 86400; s.day++; s.feedsToday = 0; }
    if (s.gateOpen) {
      s.bowl = clamp(s.bowl + PORTION_PCT * dt, 0, 100);
      if (now - s.openedAt >= PORTION_MS) s.gateOpen = false;
    }
    if (now < s.nextCheck) return;
    s.nextCheck = now + 250;
    s.level = c.sensor ? s.bowl : NaN;
    if (c.internet) s.meals.forEach((meal, i) => {
      if (meal.enabled && meal.minute === Math.floor(s.clock / 60) && s.servedOn[i] !== s.day && feed(s, c, 'scheduled meal')) s.servedOn[i] = s.day;
    });
    s.lowReadings = s.level <= TOP_UP_BELOW ? Math.min(s.lowReadings + 1, 5) : 0;
    if (s.lowReadings === 5 && (s.toppedUpAt === null || s.uptime - s.toppedUpAt >= TOP_UP_GAP_S) && feed(s, c, 'bowl was low')) s.toppedUpAt = s.uptime;
  },
  act: { cat: (s, c, what) => { s.bowl = what === 'all' ? 0 : Math.max(0, s.bowl - 15); } },
  get: {
    '/api/state': (s, c) => ({
      level: s.level, feedsToday: s.feedsToday, maxFeeds: MAX_FEEDS, lastFeed: s.lastFeed, gateOpen: s.gateOpen,
      timeKnown: c.internet, time: `${hhmm(s.clock / 60)}:${String(Math.floor(s.clock % 60)).padStart(2, '0')}`, meals: s.meals,
    }),
  },
  post: {
    '/api/meal': (s, c, form) => {
      const slot = Number(form.slot), minute = Number(form.minute);
      if (!(slot >= 0 && slot <= 2) || !(minute >= 0 && minute <= 1439)) return [400, 'Check the meal time.'];
      s.meals[slot] = { minute, enabled: form.enabled === '1' };
      s.servedOn[slot] = -1;
      return 'Saved.';
    },
    '/api/feed': (s, c) => (feed(s, c, 'fed by hand') ? 'Serving now.' : [409, s.gateOpen ? 'Already serving.' : "Today's limit has been reached."]),
  },
  outputs: (s) => [['Gate', s.gateOpen ? 'open' : 'closed']],
};

function feed(s, c, why) {
  if (s.gateOpen || s.feedsToday >= MAX_FEEDS) return false;
  s.gateOpen = true;
  s.openedAt = s.now;
  s.feedsToday++;
  s.lastFeed = c.internet ? `Last: ${hhmm(s.clock / 60)}, ${why}` : `Last: ${why}`;
  return true;
}
