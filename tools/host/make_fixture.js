// Builds fixtures/payload.json by running the real backend (backend/Code.gs)
// over the December schedule emails. The weather block is made-up sample data.
// Usage: node tools/host/make_fixture.js
const fs = require('fs');
const path = require('path');
const { loadCode, fixture } = require('../../backend/test/load');

const gs = loadCode();
const emails = [
  ['INO #230 Schedule 11/30/26 - 12/06/26', 'week-2026-11-30.html'],
  ['INO #230 Schedule 12/07/26 - 12/13/26', 'week-2026-12-07.html'],
  ['INO #230 Schedule 12/14/26 - 12/20/26', 'week-2026-12-14.html'],
].map(([subject, file], i) => ({ subject, html: fixture(file), date: i }));

const schedule = JSON.parse(JSON.stringify(gs.mergeSchedules(emails, '2026-12-16')));

// Sample weather for Tempe, Dec 16-22 (not real observations).
const weather = gs.convertWeather({
  current: { temperature_2m: 66.6, weather_code: 2, is_day: 1 },
  daily: {
    time: ['2026-12-16', '2026-12-17', '2026-12-18', '2026-12-19', '2026-12-20', '2026-12-21', '2026-12-22'],
    weather_code: [2, 0, 3, 61, 80, 1, 0],
    temperature_2m_max: [68.2, 70.4, 64.9, 58.1, 60.3, 66.0, 69.8],
    temperature_2m_min: [45.1, 46.8, 49.0, 47.2, 44.6, 43.9, 45.5],
    precipitation_probability_max: [0, 0, 20, 70, 40, 5, 0],
    sunrise: ['2026-12-16T07:24', '2026-12-17T07:25', '2026-12-18T07:25', '2026-12-19T07:26',
      '2026-12-20T07:26', '2026-12-21T07:27', '2026-12-22T07:27'],
    sunset: ['2026-12-16T17:24', '2026-12-17T17:24', '2026-12-18T17:25', '2026-12-19T17:25',
      '2026-12-20T17:26', '2026-12-21T17:26', '2026-12-22T17:27'],
  },
});

const payload = {
  v: 1,
  generated: '2026-12-16T15:00:00-07:00',
  weeks: schedule.weeks,
  shifts: schedule.shifts,
  meetings: [{ d: '2026-12-17', t: 525, label: 'Store meeting' }],  // sample, to show the marker
  weather,
  errors: [],
};
const out = path.join(__dirname, 'fixtures', 'payload.json');
fs.writeFileSync(out, JSON.stringify(payload) + '\n');
console.log('wrote', out, JSON.stringify(payload).length, 'bytes');
