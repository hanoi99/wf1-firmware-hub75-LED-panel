// Runs data/app.js UNCHANGED against the real firmware responses (build/web_contract).
// Fake DOM instead of a browser: finds format/naming errors between the UI and the firmware.
const { spawn } = require('child_process');
const fs = require('fs');
const path = require('path');
const vm = require('vm');
const root = path.join(__dirname, '..', '..', '..');
const html = fs.readFileSync(path.join(root, 'data', 'index.html'), 'utf8');
const appJs = fs.readFileSync(path.join(root, 'data', 'app.js'), 'utf8');

// --- 1. static: every $('#id') in the JS must exist in the HTML -------------------------------
const ids = new Set([...html.matchAll(/id="([\w-]+)"/g)].map((m) => m[1]));
const missingIds = [...new Set([...appJs.matchAll(/\$\('#([\w-]+)/g)].map((m) => m[1]))].filter((i) => !ids.has(i));

// --- 2. Firmware als Kindprozess --------------------------------------------------------------
const child = spawn(path.join(root, 'build', 'web_contract'), [], { stdio: ['pipe', 'pipe', 'inherit'] });
let buf = ''; const waiters = [];
child.stdout.on('data', (d) => {
  buf += d;
  let i;
  while ((i = buf.indexOf('\n')) >= 0) {
    const line = buf.slice(0, i); buf = buf.slice(i + 1);
    if (/^\d{3}\t/.test(line) && waiters.length) waiters.shift()(line);
  }
});
const rawCall = (method, uri, body) => new Promise((res) => { waiters.push(res); child.stdin.write(`${method}\t${uri}\t${body || ''}\n`); });
async function fetchShim(url, opt) {
  const method = (opt && opt.method) || 'GET';
  const body = opt && opt.body ? String(opt.body) : '';
  const line = await rawCall(method, url, body);
  const [code, , ...rest] = line.split('\t');
  const text = rest.join('\t');
  return { ok: +code >= 200 && +code < 300, status: +code, json: async () => JSON.parse(text) };
}

// --- 3. Fake-DOM -----------------------------------------------------------------------------
const cache = {}; const log = [];
function makeEl(tag) {
  const cls = new Set();
  const el = {
    tag, children: [], dataset: {}, style: {}, value: '', textContent: '', checked: false, hidden: false, className: '',
    classList: { add: (c) => cls.add(c), remove: (c) => cls.delete(c), contains: (c) => cls.has(c), toggle: (c, f) => { (f === undefined ? !cls.has(c) : f) ? cls.add(c) : cls.delete(c); } },
    append(...n) { el.children.push(...n); }, replaceChildren(...n) { el.children = n; }, add(o) { el.children.push(o); },
    addEventListener(t, f) { el['on' + t] = f; }, closest() { return el; }, querySelector() { return makeEl('q'); },
  };
  Object.defineProperty(el, 'innerHTML', { set() { el.children = [makeEl('s'), makeEl('s'), makeEl('s')]; }, get() { return ''; } });
  return el;
}
const sel = (s) => (cache[s] = cache[s] || makeEl(s));
const messages = [];
const sandbox = {
  document: { querySelector: sel, querySelectorAll: () => [], createElement: makeEl, createTextNode: (t) => ({ text: t }), activeElement: null },
  Option: function (text, value) { return { text, value }; },
  fetch: fetchShim, URLSearchParams, TextEncoder, setInterval: () => 0, setTimeout, console,
};
vm.createContext(sandbox);
const get = (expr) => vm.runInContext(expr, sandbox);
const fails = [];
const check = (cond, msg) => { if (!cond) fails.push(msg); else console.log('  ok  ' + msg); };

(async () => {
  console.log('Static check');
  check(missingIds.length === 0, 'all IDs from app.js exist in index.html' + (missingIds.length ? ' (missing: ' + missingIds.join(', ') + ')' : ''));

  console.log('Loading');
  vm.runInContext(appJs, sandbox);
  await new Promise((r) => setTimeout(r, 400));
  const conn = sel('#connection');
  check(conn.classList.contains('online'), 'connection indicator "online" (not "Unreachable")');
  const status = get('status');
  check(status && status.scenes.length === 17, 'status loaded, 17 scenes');
  check(sel('#scene-groups').children.length > 0, 'scene list built');
  const cards = sel('#scene-groups').children.filter((c) => c.className === 'scene-grid').reduce((n, g) => n + g.children.length, 0);
  check(cards === 17, 'all 17 scene cards created (' + cards + ')');
  check(sel('#active-title').textContent === 'Campfire', 'active scene "Campfire" shown');
  check(sel('#brightness').value === 96 || sel('#brightness').value == 96, 'brightness set');
  check(/bytes/.test(sel('#counter').textContent) && !/undefined/.test(sel('#counter').textContent), 'text counter without "undefined": ' + sel('#counter').textContent);
  check(/Heap/.test(sel('#sys').textContent) && !/NaN|undefined/.test(sel('#sys').textContent), 'system line: ' + sel('#sys').textContent);
  check(sel('#options').children.length >= 3, 'options of the fire scene (' + sel('#options').children.length + ')');

  console.log('Interaction');
  const click = async (selector, target) => { await sel(selector).onclick({ target }); await new Promise((r) => setTimeout(r, 150)); };
  const lastMsg = () => sel('#message-status').textContent;
  // select a scene (click on a card in the container)
  const card = { dataset: { scene: 'clock' }, closest: () => card };
  await sel('#scene-groups').onclick({ target: card }); await new Promise((r) => setTimeout(r, 200));
  check(get('status.scene') === 'clock' && !/Error/.test(lastMsg()), 'scene "clock" activated: ' + lastMsg());
  // Text
  sel('#message').value = 'Grüße & Äpfel + ß';
  await sel('#text-send').onclick(); await new Promise((r) => setTimeout(r, 200));
  check(get('status.scene') === 'text' && get('status.text') === 'Grüße & Äpfel + ß', 'text sent, scene "text", umlauts/&/+ intact: ' + lastMsg());
  // change an option (first option of the text scene = font select)
  const optEl = sel('#options').children[0].children[1];
  optEl.value = '3'; await optEl.onchange(); await new Promise((r) => setTimeout(r, 150));
  await rawCall('GET', '/api/status').then((l) => { const j = JSON.parse(l.split('\t').slice(2).join('\t')); check(j.scenes[0].opts[0].v === 3, 'option font=3 saved: ' + lastMsg()); });
  // Helligkeit
  sel('#brightness').value = '120'; await sel('#brightness').onchange({ target: { value: '120' } }); await new Promise((r) => setTimeout(r, 150));
  await get('loadAll()'); check(get('status.brightness') === 120, 'brightness 120 saved: ' + lastMsg());
  // Demo (empty ID list = all scenes -> all boxes ticked)
  check(get("status.demo.ids") === '' , 'demo list initially empty (= all)');
  sel('#demo-on').checked = true; await sel('#demo-on').onchange({ target: { checked: true } }); await new Promise((r) => setTimeout(r, 200));
  check(get('status.demo.on') === true && !/Error/.test(lastMsg()), 'demo mode switched on: ' + lastMsg() + ' ids="' + get('status.demo.ids') + '"');
  sel('#demo-sec').value = '45'; await sel('#demo-sec').onchange(); await new Promise((r) => setTimeout(r, 200));
  check(get('status.demo.sec') === 45, 'demo interval 45 s saved');
  // Poll
  await get('poll()'); check(conn.classList.contains('online'), 'polling (/api/state) works');
  // WiFi
  await sel('#wifi-scan').onclick(); await new Promise((r) => setTimeout(r, 1500));
  check(!/Error/.test(lastMsg()), 'WiFi scan: ' + lastMsg());
  check(sel('#wifi-list').children.length === 2, 'WiFi list after scan (2 networks)');
  sel('#wifi-ssid').value = 'HomeNet'; sel('#wifi-pass').value = 'secret1234';
  await sel('#wifi-save').onclick(); await new Promise((r) => setTimeout(r, 150));
  check(/connect/i.test(lastMsg()), 'save WiFi: ' + lastMsg());

  const fg = await rawCall('POST', '/api/wifi/forget', ''); check(fg.startsWith('200'), 'forget WiFi');
  const wj = JSON.parse((await rawCall('GET', '/api/wifi')).split('\t').slice(2).join('\t')); check(wj.ssid === '', 'saved SSID is empty');
  // Display-Tuning
  check(get('status.disp.hz') > 0 && get('status.disp.spd') === 8 && get('status.disp.lat') === 12, 'status contains the disp block: ' + sel('#disp-info').textContent);
  sel('#disp-spd').value = '20'; sel('#disp-lat').value = '12'; sel('#disp-clk').value = '0'; sel('#disp-db').value = '0'; sel('#disp-hz').value = '120';
  await sel('#disp-save').onclick(); await new Promise((r) => setTimeout(r, 200));
  check(/restart/i.test(lastMsg()), 'save display tuning: ' + lastMsg());
  const bad = await rawCall('POST', '/api/display', 'spd=12'); check(bad.startsWith('400'), 'invalid clock is rejected');

  child.kill();
  console.log(fails.length ? '\nFEHLGESCHLAGEN:\n - ' + fails.join('\n - ') : '\nUI-KONTRAKTTEST OK');
  process.exit(fails.length ? 1 : 0);
})().catch((e) => { console.error('Testfehler', e); child.kill(); process.exit(2); });
