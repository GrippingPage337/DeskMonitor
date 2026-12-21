// Loads Code.gs into a sandbox so Node can call its pure helpers.
// Apps Script services (GmailApp, UrlFetchApp, ...) are left undefined;
// tests that need them pass stubs in.
const fs = require('fs');
const path = require('path');
const vm = require('vm');

function loadCode(globals = {}) {
  const src = fs.readFileSync(path.join(__dirname, '..', 'Code.gs'), 'utf8');
  const ctx = vm.createContext({ ...globals });
  vm.runInContext(src, ctx, { filename: 'Code.gs' });
  return ctx;
}

function fixture(name) {
  return fs.readFileSync(path.join(__dirname, 'fixtures', name), 'utf8');
}

module.exports = { loadCode, fixture };
