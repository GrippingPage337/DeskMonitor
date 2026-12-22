/**
 * DeskMonitor backend (Google Apps Script web app).
 *
 * Reads In-N-Out schedule emails from the owner's Gmail, fetches the Tempe
 * forecast from Open-Meteo, and returns one compact JSON document to the
 * ESP32. The board stores only this web app's URL and a shared key.
 *
 * Setup (see README):
 *   1. Script properties: SECRET_KEY = a long random string.
 *   2. Deploy > New deployment > Web app: execute as Me, access Anyone.
 *   3. Requests must carry ?key=SECRET_KEY.
 *
 * Everything below the "Pure helpers" line has no Apps Script dependencies,
 * so backend/test can load this file in Node and test it.
 */

var CONFIG = {
  sender: 'no.reply@innout.com',
  searchDays: 28,
  latitude: 33.4255,
  longitude: -111.94,
  cacheSeconds: 600,
  utcOffsetMinutes: -7 * 60 // Arizona: MST all year, no DST.
};

// ---------------------------------------------------------------------------
// Apps Script entry points
// ---------------------------------------------------------------------------

function doGet(e) {
  var params = (e && e.parameter) || {};
  var expected = PropertiesService.getScriptProperties().getProperty('SECRET_KEY');
  if (!expected || !safeEquals(String(params.key || ''), expected)) {
    return jsonOutput({ v: 1, error: 'unauthorized' });
  }

  var cache = CacheService.getScriptCache();
  if (params.fresh !== '1') {
    var cached = cache.get('payload');
    if (cached) return ContentService.createTextOutput(cached).setMimeType(ContentService.MimeType.JSON);
  }

  var payload = buildPayload(new Date());
  var text = JSON.stringify(payload);
  if (payload.errors.length === 0) cache.put('payload', text, CONFIG.cacheSeconds);
  return ContentService.createTextOutput(text).setMimeType(ContentService.MimeType.JSON);
}

/** Run this from the editor to see what the board would get. */
function debugPayload() {
  Logger.log(JSON.stringify(buildPayload(new Date()), null, 1));
}

function buildPayload(now) {
  var errors = [];
  var schedule = { shifts: [], meetings: [], weeks: [] };
  var weather = null;

  try {
    schedule = loadSchedule(now);
  } catch (err) {
    errors.push('schedule: ' + err.message);
  }
  try {
    weather = loadWeather();
  } catch (err) {
    errors.push('weather: ' + err.message);
  }

  return {
    v: 1,
    generated: formatLocalIso(now, CONFIG.utcOffsetMinutes),
    weeks: schedule.weeks,
    shifts: schedule.shifts,
    meetings: schedule.meetings,
    weather: weather,
    errors: errors
  };
}

// Use the Advanced Gmail service with gmail.readonly. GmailApp.search would
// require the broader https://mail.google.com/ scope. Only open matching
// messages. Do not traverse replies or read attachments from a whole thread.
function scheduleBody(root) {
  var html = null, plain = null;
  function visit(part) {
    if (!part || part.filename) return;
    var data = part.body && part.body.data;
    if (data && part.mimeType === 'text/html' && !html) html = data;
    if (data && part.mimeType === 'text/plain' && !plain) plain = data;
    (part.parts || []).forEach(visit);
  }
  visit(root);
  if (!html && !plain) return '';
  return Utilities.newBlob(Utilities.base64DecodeWebSafe(html || plain)).getDataAsString('UTF-8');
}

function loadSchedule(now) {
  var query = 'from:' + CONFIG.sender + ' subject:Schedule newer_than:' + CONFIG.searchDays + 'd';
  var hits = Gmail.Users.Messages.list('me', { q: query, maxResults: 50 });
  if (hits.nextPageToken) throw new Error('narrow the schedule filter');
  var emails = [];
  (hits.messages || []).forEach(function (ref) {
    var msg = Gmail.Users.Messages.get('me', ref.id, { format: 'full' });
    var headers = {};
    (msg.payload.headers || []).forEach(function (h) { headers[h.name.toLowerCase()] = h.value; });
    var sender = headers.from || '';
    var address = (sender.match(/<([^>]+)>/) || [null, sender])[1].trim().toLowerCase();
    if (address !== CONFIG.sender.toLowerCase() || !parseSubject(headers.subject)) return;
    emails.push({ subject: headers.subject, html: scheduleBody(msg.payload), date: Number(msg.internalDate) });
  });
  var today = localDateString(now, CONFIG.utcOffsetMinutes);
  return mergeSchedules(emails, today);
}

function loadWeather() {
  var url = 'https://api.open-meteo.com/v1/forecast'
    + '?latitude=' + CONFIG.latitude + '&longitude=' + CONFIG.longitude
    + '&current=temperature_2m,weather_code,is_day'
    + '&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,sunrise,sunset'
    + '&temperature_unit=fahrenheit&timezone=America%2FPhoenix&forecast_days=7';
  var res = UrlFetchApp.fetch(url, { muteHttpExceptions: true });
  if (res.getResponseCode() !== 200) throw new Error('HTTP ' + res.getResponseCode());
  return convertWeather(JSON.parse(res.getContentText()));
}

function jsonOutput(obj) {
  return ContentService.createTextOutput(JSON.stringify(obj)).setMimeType(ContentService.MimeType.JSON);
}

// ---------------------------------------------------------------------------
// Pure helpers (no Apps Script services below this line)
// ---------------------------------------------------------------------------

var DAY_NAMES = ['MON', 'TUE', 'WED', 'THU', 'FRI', 'SAT', 'SUN'];
var TIME_RANGE_RE = /(\d{1,2}):(\d{2})\s*([ap])\.?m\.?\s*-\s*(\d{1,2}):(\d{2})\s*([ap])\.?m\.?/i;

function safeEquals(a, b) {
  if (a.length !== b.length) return false;
  var diff = 0;
  for (var i = 0; i < a.length; i++) diff |= a.charCodeAt(i) ^ b.charCodeAt(i);
  return diff === 0;
}

function pad2(n) {
  return (n < 10 ? '0' : '') + n;
}

/** Date -> "YYYY-MM-DD" in a fixed UTC offset. */
function localDateString(date, offsetMinutes) {
  var d = new Date(date.getTime() + offsetMinutes * 60000);
  return d.getUTCFullYear() + '-' + pad2(d.getUTCMonth() + 1) + '-' + pad2(d.getUTCDate());
}

/** Date -> "YYYY-MM-DDTHH:MM:SS-07:00" in a fixed UTC offset. */
function formatLocalIso(date, offsetMinutes) {
  var d = new Date(date.getTime() + offsetMinutes * 60000);
  var sign = offsetMinutes < 0 ? '-' : '+';
  var abs = Math.abs(offsetMinutes);
  return d.toISOString().slice(0, 19) + sign + pad2(Math.floor(abs / 60)) + ':' + pad2(abs % 60);
}

function ymd(y, m, d) {
  return y + '-' + pad2(m) + '-' + pad2(d);
}

/** Adds days to a "YYYY-MM-DD" string. */
function addDays(dateStr, days) {
  var p = dateStr.split('-');
  var t = Date.UTC(+p[0], +p[1] - 1, +p[2]) + days * 86400000;
  var d = new Date(t);
  return ymd(d.getUTCFullYear(), d.getUTCMonth() + 1, d.getUTCDate());
}

/** 0 = Monday ... 6 = Sunday. */
function weekdayIndex(dateStr) {
  var p = dateStr.split('-');
  return (new Date(Date.UTC(+p[0], +p[1] - 1, +p[2])).getUTCDay() + 6) % 7;
}

function mondayOf(dateStr) {
  return addDays(dateStr, -weekdayIndex(dateStr));
}

function to24(hour, minute, ap) {
  var h = hour % 12;
  if (ap.toLowerCase() === 'p') h += 12;
  return h * 60 + minute;
}

/** "06:00pm-11:30pm" -> {s:1080, e:1410}. Earlier ends roll past midnight. Equal times need review. */
function parseTimeRange(text) {
  var m = TIME_RANGE_RE.exec(text);
  if (!m) return null;
  if (+m[1] < 1 || +m[1] > 12 || +m[4] < 1 || +m[4] > 12 || +m[2] > 59 || +m[5] > 59) return null;
  var s = to24(+m[1], +m[2], m[3]);
  var e = to24(+m[4], +m[5], m[6]);
  if (e === s) return null;
  if (e < s) e += 1440;
  return { s: s, e: e, match: m[0] };
}

function decodeEntities(s) {
  return s
    .replace(/&nbsp;/gi, ' ')
    .replace(/&amp;/gi, '&')
    .replace(/&lt;/gi, '<')
    .replace(/&gt;/gi, '>')
    .replace(/&quot;/gi, '"')
    .replace(/&#39;|&apos;/gi, "'")
    .replace(/&#(\d+);/g, function (_, n) { return String.fromCharCode(+n); });
}

function stripTags(html) {
  return decodeEntities(
    html
      .replace(/<(script|style)[\s\S]*?<\/\1>/gi, ' ')
      .replace(/<br\s*\/?>/gi, ' ')
      .replace(/<[^>]+>/g, ' ')
  ).replace(/\s+/g, ' ').trim();
}

/**
 * "INO #230 Schedule 12/14/26 - 12/20/26" -> {start:"2026-12-14", end:"2026-12-20"}.
 * Returns null for mail that isn't a schedule.
 */
function parseSubject(subject) {
  var m = /Schedule.*?(\d{1,2})\/(\d{1,2})\/(\d{2,4})\s*-\s*(\d{1,2})\/(\d{1,2})\/(\d{2,4})/i.exec(subject || '');
  if (!m) return null;
  var y1 = +m[3] < 100 ? 2000 + +m[3] : +m[3];
  var y2 = +m[6] < 100 ? 2000 + +m[6] : +m[6];
  return { start: ymd(y1, +m[1], +m[2]), end: ymd(y2, +m[4], +m[5]) };
}

/** Picks the year for a bare MM/DD so it falls inside the subject's range (handles Dec -> Jan). */
function resolveDate(month, day, range) {
  var y1 = +range.start.slice(0, 4);
  var y2 = +range.end.slice(0, 4);
  var candidates = [ymd(y1, month, day), ymd(y2, month, day)];
  for (var i = 0; i < candidates.length; i++) {
    if (candidates[i] >= range.start && candidates[i] <= range.end) return candidates[i];
  }
  return candidates[0];
}

/** Turns one day's cell text into a shift record. */
function interpretCell(date, cellText) {
  var text = cellText.replace(/&[nm]dash;|[–—]/gi, '-').replace(/\s+/g, ' ').trim();
  var t = parseTimeRange(text);
  if (t) {
    var rec = { d: date, s: t.s, e: t.e };
    var rest = text.replace(t.match, '').replace(/^[\s,;:-]+|[\s,;:-]+$/g, '');
    if (TIME_RANGE_RE.test(rest)) return { d: date, note: 'CHECK' };
    if (rest) rec.note = rest.slice(0, 32);
    return rec;
  }
  if (/^off$/i.test(text)) return { d: date, off: true };
  if (/^vac$/i.test(text)) return { d: date, off: true, note: text };
  return { d: date, note: 'CHECK' };
}

function parseMeetings(text) {
  var out = [];
  // Capitalized words before "Meeting", so a preceding "12:00am" isn't swallowed.
  var re = /\b((?:[A-Z][a-z]+\s+){0,4}Meeting)\s+on\s+(\d{1,2})\/(\d{1,2})\/(\d{2,4})\s+at\s+(\d{1,2}):(\d{2})\s*([AaPp])\.?[Mm]\.?/g;
  var m;
  while ((m = re.exec(text)) !== null) {
    var year = +m[4] < 100 ? 2000 + +m[4] : +m[4];
    var label = m[1].replace(/^\s*mandatory\s+/i, '').trim().toLowerCase();
    label = label.charAt(0).toUpperCase() + label.slice(1);
    out.push({ d: ymd(year, +m[2], +m[3]), t: to24(+m[5], +m[6], m[7]), label: label });
  }
  return out;
}

/**
 * Parses one schedule email.
 * Returns {range, days:[shift records], meetings:[...]} or null if it isn't a schedule.
 */
function parseScheduleEmail(subject, html) {
  var range = parseSubject(subject);
  if (!range || weekdayIndex(range.start) !== 0 || addDays(range.start, 6) !== range.end) return null;

  var days = [];
  var seen = {};

  // Primary: the documented <th>DAY:<br>MM/DD</th><td>...</td> pairs.
  var pairRe = /<th\b[^>]*>([\s\S]*?)<\/th>\s*<td\b[^>]*>([\s\S]*?)<\/td>/gi;
  var m;
  while ((m = pairRe.exec(html)) !== null) {
    var head = stripTags(m[1]);
    var hm = /^(MON|TUE|WED|THU|FRI|SAT|SUN)\w*:?\s*(\d{1,2})\/(\d{1,2})/i.exec(head);
    if (!hm) continue;
    var date = resolveDate(+hm[2], +hm[3], range);
    if (date !== addDays(range.start, DAY_NAMES.indexOf(hm[1].toUpperCase()))) continue;
    if (seen[date]) { days[seen[date] - 1] = { d: date, note: 'CHECK' }; continue; }
    seen[date] = days.length + 1;
    days.push(interpretCell(date, stripTags(m[2])));
  }

  var text = stripTags(html);

  // Fallback: plain text, for a layout change that breaks the th/td pairing.
  if (days.length === 0) {
    var textRe = /\b(MON|TUE|WED|THU|FRI|SAT|SUN):\s*(\d{1,2})\/(\d{1,2})\s+(OFF|\d{1,2}:\d{2}\s*[ap]m\s*-\s*\d{1,2}:\d{2}\s*[ap]m)/gi;
    while ((m = textRe.exec(text)) !== null) {
      var d2 = resolveDate(+m[2], +m[3], range);
      if (d2 !== addDays(range.start, DAY_NAMES.indexOf(m[1].toUpperCase()))) continue;
      if (seen[d2]) { days[seen[d2] - 1] = { d: d2, note: 'CHECK' }; continue; }
      seen[d2] = days.length + 1;
      days.push(interpretCell(d2, m[4]));
    }
  }

  days.sort(function (a, b) { return a.d < b.d ? -1 : a.d > b.d ? 1 : 0; });
  return { range: range, days: days, meetings: parseMeetings(text) };
}

/**
 * Combines parsed emails. Within a week, the newest email wins.
 * emails: [{subject, html, date(ms)}]. today: "YYYY-MM-DD" local.
 * Keeps shifts from the day before this week's Monday onward, so an overnight
 * Sunday shift still shows on Monday morning.
 */
function mergeSchedules(emails, today) {
  var byWeek = {};
  emails.forEach(function (email) {
    var parsed = parseScheduleEmail(email.subject, email.html);
    if (!parsed) return;  // Even an unreadable revision supersedes an older copy.
    var key = mondayOf(parsed.range.start);
    var prev = byWeek[key];
    if (!prev || email.date > prev.date) byWeek[key] = { date: email.date, parsed: parsed };
  });

  var from = addDays(mondayOf(today), -1);
  var weeks = Object.keys(byWeek).sort();
  var shifts = [];
  var meetings = [];
  var meetingSeen = {};
  weeks.forEach(function (key) {
    var p = byWeek[key].parsed;
    // A missing row must never become an implied day off.
    for (var day = 0; day < 7; day++) {
      var date = addDays(key, day);
      if (!p.days.some(function (rec) { return rec.d === date; })) p.days.push({d:date, note:'CHECK'});
    }
    p.days.sort(function(a,b) { return a.d.localeCompare(b.d); });
    p.days.forEach(function (rec) {
      if (rec.d >= from) shifts.push(rec);
    });
    p.meetings.forEach(function (mt) {
      var id = mt.d + '@' + mt.t;
      if (mt.d >= from && !meetingSeen[id]) {
        meetingSeen[id] = true;
        meetings.push(mt);
      }
    });
  });

  return {
    weeks: weeks.filter(function (w) { return addDays(w, 6) >= from; }),
    shifts: shifts,
    meetings: meetings
  };
}

/** "2026-12-20T07:17" -> 437 (minutes after local midnight). */
function isoToMinutes(iso) {
  var m = /T(\d{2}):(\d{2})/.exec(iso || '');
  return m ? +m[1] * 60 + +m[2] : null;
}

/** Open-Meteo response -> the compact weather block. */
function convertWeather(om) {
  var cur = om.current || {};
  var daily = om.daily || {};
  var days = [];
  var n = (daily.time || []).length;
  for (var i = 0; i < n; i++) {
    days.push({
      d: daily.time[i],
      hi: Math.round(daily.temperature_2m_max[i]),
      lo: Math.round(daily.temperature_2m_min[i]),
      code: daily.weather_code[i],
      rain: daily.precipitation_probability_max[i] == null ? 0 : daily.precipitation_probability_max[i],
      rise: isoToMinutes(daily.sunrise[i]),
      set: isoToMinutes(daily.sunset[i])
    });
  }
  return {
    now: { t: Math.round(cur.temperature_2m), code: cur.weather_code, day: cur.is_day },
    days: days
  };
}
