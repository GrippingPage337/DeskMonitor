const test = require('node:test');
const assert = require('node:assert/strict');
const { loadCode, fixture } = require('./load');

function stubs({ key = 'sekrit', gmailThrows = false, weatherCode = 200 } = {}) {
  const cache = new Map();
  const calls = { gmail: 0, fetch: 0 };
  return {
    calls,
    cache,
    globals: {
      PropertiesService: { getScriptProperties: () => ({ getProperty: (k) => (k === 'SECRET_KEY' ? key : null) }) },
      CacheService: { getScriptCache: () => ({ get: (k) => cache.get(k) || null, put: (k, v) => cache.set(k, v) }) },
      ContentService: {
        MimeType: { JSON: 'json' },
        createTextOutput: (text) => ({ text, setMimeType() { return this; } })
      },
      Gmail: {Users:{Messages:{
        list: (user, {q}) => {
          calls.gmail++;
          assert.equal(user, 'me');
          assert.match(q, /subject:Schedule/);
          if (gmailThrows) throw new Error('quota');
          return {messages:[{id:'ok'}, {id:'other'}]};
        },
        get: (u,id,opts) => {
          assert.equal(opts.format,'full');
          const data = Buffer.from(fixture('week-2026-12-14.html')).toString('base64url');
          return {internalDate: id === 'ok' ? '5' : '6', payload: {
            headers: [{name:'From',value:id === 'ok' ? 'Schedules <no.reply@innout.com>' : 'elsewhere@example.org'},
                      {name:'Subject',value:'INO #230 Schedule 12/14/26 - 12/20/26'}],
            parts: [{mimeType:'text/plain', body:{data:'bm8'}},
                    {parts:[{mimeType:'text/html',body:{data:id === 'ok' ? data : 'bm8'}}]}]
          }};
        }
      }}},
      Utilities: {
        base64DecodeWebSafe: s=>Buffer.from(s, 'base64url'),
        newBlob: b=>({getDataAsString:()=>b.toString()})
      },
      UrlFetchApp: {
        fetch: () => {
          calls.fetch++;
          return {
            getResponseCode: () => weatherCode,
            getContentText: () => JSON.stringify({
              current: { temperature_2m: 60, weather_code: 0, is_day: 0 },
              daily: { time: [], weather_code: [], temperature_2m_max: [], temperature_2m_min: [],
                precipitation_probability_max: [], sunrise: [], sunset: [] }
            })
          };
        }
      },
      Logger: { log() {} }
    }
  };
}

test('rejects a missing or wrong key without touching Gmail', () => {
  const s = stubs();
  const gs = loadCode(s.globals);
  assert.deepEqual(JSON.parse(gs.doGet({ parameter: {} }).text), { v: 1, error: 'unauthorized' });
  assert.deepEqual(JSON.parse(gs.doGet({ parameter: { key: 'nope' } }).text), { v: 1, error: 'unauthorized' });
  assert.equal(s.calls.gmail, 0);
});

test('rejects everything when SECRET_KEY is not set', () => {
  const s = stubs({ key: null });
  const gs = loadCode(s.globals);
  assert.equal(JSON.parse(gs.doGet({ parameter: { key: '' } }).text).error, 'unauthorized');
});

test('returns the payload and caches it', () => {
  const s = stubs();
  const gs = loadCode(s.globals);
  const out = JSON.parse(gs.doGet({ parameter: { key: 'sekrit' } }).text);
  assert.equal(out.v, 1);
  assert.match(out.generated, /^\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}-07:00$/);
  assert.deepEqual(out.weather.now, { t: 60, code: 0, day: 0 });
  assert.deepEqual(out.errors, []);
  gs.doGet({ parameter: { key: 'sekrit' } });
  assert.equal(s.calls.gmail, 1, 'second call served from cache');
  gs.doGet({ parameter: { key: 'sekrit', fresh: '1' } });
  assert.equal(s.calls.gmail, 2, 'fresh=1 bypasses the cache');
});

test('one failing source reports an error and is not cached', () => {
  const s = stubs({ gmailThrows: true, weatherCode: 503 });
  const gs = loadCode(s.globals);
  const out = JSON.parse(gs.doGet({ parameter: { key: 'sekrit' } }).text);
  assert.deepEqual(out.errors, ['schedule: quota', 'weather: HTTP 503']);
  assert.deepEqual(out.shifts, []);
  assert.equal(out.weather, null);
  assert.equal(s.cache.size, 0);
});

test('buildPayload keeps shifts from the current week (Dec 16)', () => {
  const s = stubs();
  const gs = loadCode(s.globals);
  const out = JSON.parse(JSON.stringify(gs.buildPayload(new Date(Date.UTC(2026, 11, 16, 19, 0)))));
  assert.deepEqual(out.weeks, ['2026-12-14']);
  assert.equal(out.shifts.length, 7);
  assert.equal(out.shifts[0].s,1050);
});
