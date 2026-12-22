const test = require('node:test');
const assert = require('node:assert/strict');
const { loadCode, fixture } = require('./load');

const gs = loadCode();
// vm objects come from another realm; round-trip through JSON so deepEqual compares plain values.
const plain = (v) => JSON.parse(JSON.stringify(v));

const SUBJ = {
  nov30: 'INO #230 Schedule 11/30/26 - 12/06/26',
  dec07: 'INO #230 Schedule & Meeting 12/07/26 - 12/13/26',
  dec14: 'INO #230 Schedule 12/14/26 - 12/20/26'
};

test('parseSubject reads both subject styles and rejects other mail', () => {
  assert.deepEqual(plain(gs.parseSubject(SUBJ.nov30)), { start: '2026-11-30', end: '2026-12-06' });
  assert.deepEqual(plain(gs.parseSubject(SUBJ.dec07)), { start: '2026-12-07', end: '2026-12-13' });
  assert.equal(gs.parseSubject('Your time off request was approved'), null);
  assert.equal(gs.parseSubject('Sick day confirmation 12/03/26'), null);
});

test('parseTimeRange handles evening, overnight, midnight and daytime shifts', () => {
  const r = (t) => { const x = gs.parseTimeRange(t); return [x.s, x.e]; };
  assert.deepEqual(r('06:00pm-11:30pm'), [1080, 1410]);
  assert.deepEqual(r('09:00pm-02:15am'), [1260, 1575]);
  assert.deepEqual(r('03:30pm-12:00am'), [930, 1440]);
  assert.deepEqual(r('07:55am-05:00pm'), [475, 1020]);
  assert.deepEqual(r('12:00pm - 8:00pm'), [720, 1200]);
  assert.equal(gs.parseTimeRange('OFF'), null);
});

test('week of Nov 30: shifts, days off, and the store meeting', () => {
  const p = plain(gs.parseScheduleEmail(SUBJ.nov30, fixture('week-2026-11-30.html')));
  assert.deepEqual(p.days, [
    { d: '2026-11-30', s: 1080, e: 1410 },
    { d: '2026-12-01', s: 1080, e: 1425 },
    { d: '2026-12-02', off: true },
    { d: '2026-12-03', off: true },
    { d: '2026-12-04', s: 1260, e: 1575 },
    { d: '2026-12-05', s: 930, e: 1440 },
    { d: '2026-12-06', s: 930, e: 1440 }
  ]);
  assert.deepEqual(p.meetings, [{ d: '2026-12-05', t: 525, label: 'Store meeting' }]);
});

test('week of Dec 7', () => {
  const p = plain(gs.parseScheduleEmail(SUBJ.dec07, fixture('week-2026-12-07.html')));
  assert.deepEqual(p.days, [
    { d: '2026-12-07', s: 1050, e: 1380 },
    { d: '2026-12-08', off: true },
    { d: '2026-12-09', s: 990, e: 1320 },
    { d: '2026-12-10', off: true },
    { d: '2026-12-11', s: 1050, e: 1575 },
    { d: '2026-12-12', s: 1050, e: 1575 },
    { d: '2026-12-13', s: 960, e: 1440 }
  ]);
  assert.deepEqual(p.meetings, []);
});

test('week of Dec 14, including a daytime shift', () => {
  const p = plain(gs.parseScheduleEmail(SUBJ.dec14, fixture('week-2026-12-14.html')));
  assert.deepEqual(p.days, [
    { d: '2026-12-14', s: 1050, e: 1545 },
    { d: '2026-12-15', s: 900, e: 1380 },
    { d: '2026-12-16', s: 1020, e: 1350 },
    { d: '2026-12-17', s: 475, e: 1020 },
    { d: '2026-12-18', s: 1020, e: 1575 },
    { d: '2026-12-19', off: true },
    { d: '2026-12-20', off: true }
  ]);
});

test('a week that crosses New Year gets the right years', () => {
  const html = ['MON:<br>12/28', 'TUE:<br>12/29', 'WED:<br>12/30', 'THU:<br>12/31',
    'FRI:<br>01/01', 'SAT:<br>01/02', 'SUN:<br>01/03']
    .map((h) => `<tr><th style="height:50px" rowspan="1">${h}</th><td align="center">05:00pm-10:00pm</td></tr>`)
    .join('');
  const p = plain(gs.parseScheduleEmail('INO #230 Schedule 12/28/26 - 01/03/27', `<table>${html}</table>`));
  assert.deepEqual(p.days.map((d) => d.d), [
    '2026-12-28', '2026-12-29', '2026-12-30', '2026-12-31', '2027-01-01', '2027-01-02', '2027-01-03'
  ]);
});

test('unexpected cell text is kept as a note', () => {
  const html = '<tr><th>MON:<br>12/21</th><td>VAC</td></tr>'
    + '<tr><th>TUE:<br>12/22</th><td>TRAINING 09:00am-01:00pm</td></tr>'
    + '<tr><th>WED:<br>12/23</th><td>&nbsp;OFF&nbsp;</td></tr>';
  const p = plain(gs.parseScheduleEmail('INO #230 Schedule 12/21/26 - 12/27/26', html));
  assert.deepEqual(p.days, [
    { d: '2026-12-21', off: true, note: 'VAC' },
    { d: '2026-12-22', s: 540, e: 780, note: 'TRAINING' },
    { d: '2026-12-23', off: true }
  ]);
});

test('falls back to plain text when the table layout changes', () => {
  const html = '<div>MON: 12/21 05:00pm-10:00pm</div><div>TUE: 12/22 OFF</div>';
  const p = plain(gs.parseScheduleEmail('INO #230 Schedule 12/21/26 - 12/27/26', html));
  assert.deepEqual(p.days, [
    { d: '2026-12-21', s: 1020, e: 1320 },
    { d: '2026-12-22', off: true }
  ]);
});

test('mergeSchedules: newest email per week wins, old weeks drop off', () => {
  const revised = fixture('week-2026-12-14.html').replace('07:55am-05:00pm', 'OFF');
  const emails = [
    { subject: SUBJ.nov30, html: fixture('week-2026-11-30.html'), date: 1 },
    { subject: SUBJ.dec07, html: fixture('week-2026-12-07.html'), date: 2 },
    { subject: SUBJ.dec14, html: revised, date: 9 },
    { subject: SUBJ.dec14, html: fixture('week-2026-12-14.html'), date: 3 },
    { subject: 'Your time off request was approved', html: '<p>Approved</p>', date: 10 }
  ];
  const out = plain(gs.mergeSchedules(emails, '2026-12-16'));
  assert.deepEqual(out.weeks, ['2026-12-07', '2026-12-14']);
  // From Sunday Dec 13 (day before this Monday) onward.
  assert.equal(out.shifts[0].d, '2026-12-13');
  assert.equal(out.shifts.length, 8);
  assert.deepEqual(out.shifts.find((s) => s.d === '2026-12-17'), { d: '2026-12-17', off: true });
  assert.deepEqual(out.meetings, []);
});

test('date helpers use Arizona time with no DST', () => {
  // 2026-12-21 05:30 UTC is 2026-12-20 22:30 in Tempe.
  const t = new Date(Date.UTC(2026, 11, 21, 5, 30));
  assert.equal(gs.localDateString(t, -420), '2026-12-20');
  assert.equal(gs.formatLocalIso(t, -420), '2026-12-20T22:30:00-07:00');
  // July: still -07:00.
  assert.equal(gs.formatLocalIso(new Date(Date.UTC(2026, 6, 4, 19, 0)), -420), '2026-07-04T12:00:00-07:00');
  assert.equal(gs.mondayOf('2026-12-20'), '2026-12-14');
  assert.equal(gs.mondayOf('2026-12-21'), '2026-12-21');
  assert.equal(gs.addDays('2026-12-31', 1), '2027-01-01');
});

test('convertWeather produces the compact block', () => {
  const om = {
    current: { temperature_2m: 66.6, weather_code: 2, is_day: 1 },
    daily: {
      time: ['2026-12-20', '2026-12-21'],
      weather_code: [3, 61],
      temperature_2m_max: [70.4, 64.5],
      temperature_2m_min: [44.6, 48.1],
      precipitation_probability_max: [10, null],
      sunrise: ['2026-12-20T07:17', '2026-12-21T07:18'],
      sunset: ['2026-12-20T17:23', '2026-12-21T17:24']
    }
  };
  assert.deepEqual(plain(gs.convertWeather(om)), {
    now: { t: 67, code: 2, day: 1 },
    days: [
      { d: '2026-12-20', hi: 70, lo: 45, code: 3, rain: 10, rise: 437, set: 1043 },
      { d: '2026-12-21', hi: 65, lo: 48, code: 61, rain: 0, rise: 438, set: 1044 }
    ]
  });
});

test('safeEquals', () => {
  assert.equal(gs.safeEquals('abc', 'abc'), true);
  assert.equal(gs.safeEquals('abc', 'abd'), false);
  assert.equal(gs.safeEquals('abc', 'abcd'), false);
});

test('blank, invalid, equal and split shifts require review', () => {
  for(const text of ['', '13:00pm-01:00am','9:60am-1:00pm','11:00am-11:00am',
                     '9:00am-12:00pm 4:00pm-8:00pm', '??']) {
    assert.deepEqual(plain(gs.interpretCell('2026-12-14',text)),{d:'2026-12-14',note:'CHECK'});
  }
  assert.equal(gs.interpretCell('2026-12-14','5:00pm–1:15am').e,1515);
});

test('a broken latest revision cannot revive older shifts', () => {
  const r=gs.mergeSchedules([{subject:SUBJ.dec14, html:fixture('week-2026-12-14.html'),date:2},
                             {subject:SUBJ.dec14, html:'unreadable',date:3}], '2026-12-15');
  assert.equal(r.shifts.length,7);
  assert.ok(r.shifts.every(x=>!x.off && x.note==='CHECK'));
});
test('a wrong weekday never moves a shift onto another date',()=>{
  const r=gs.mergeSchedules([{subject:SUBJ.dec14,html:'<th>FRI: 12/14</th><td>OFF</td>',date:1}],'2026-12-16');
  assert.equal(r.shifts[0].note,'CHECK');
});
