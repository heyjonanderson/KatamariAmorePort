// Builds the game's data from the player's decrypted IPA, inside this browser (import.html). Nothing is sent anywhere. Messages out: { step, done, total } while working, then { ok, files, audio, mb } or { error }.
importScripts('ipa.js?v=2', 'pack.js?v=3');
const MODS = ['stage', 'models', 'strings', 'names', 'info', 'core', 'ui', 'play', 'extra'], NEEDS_TEX = new Set(['models', 'core']);
const LABEL = { stage: 'Stage lists', models: 'Models', strings: 'Text', names: 'Object names', info: 'Object descriptions', core: 'Katamari and Prince', ui: 'Menus and pictures', play: 'Stage rules', extra: 'Mini games and story' };
const say = m => postMessage(m), K = self.KIpa, { build, KStore } = self.KPack;
// the modules were written for Node and for a page; here each one runs in its own scope with a tiny require()
const cache = {};
async function mod(file) {
  if (cache[file]) return cache[file].exports; const r = await fetch(file, { cache: 'no-cache' }); if (!r.ok) throw new Error('could not load ' + file); const src = await r.text(), m = cache[file] = { exports: {} };
  for (const q of src.matchAll(/require\('(\.[^']+)'\)/g)) await mod(q[1].replace(/^\.\.\//, '').replace(/^\.\//, 'imp/'));
  for (const q of src.matchAll(/need\('(\w+)'\)/g)) await mod('imp/imp_' + q[1] + '.js');
  new Function('module', 'exports', 'require', src)(m, m.exports, p => cache[p.replace(/^\.\.\//, '').replace(/^\.\//, 'imp/')].exports); return m.exports;
}
async function run(file) {
  const app = await K.appFromBlob(file), list = app.list();
  if (!list.includes('S001MIS.dat') || !list.includes('S021MIS.dat')) throw new Error('This IPA is not Katamari Amore 1.3.2 (stage files are missing).');
  const cafs = list.filter(n => /^[^/]+\.caf$/.test(n)).sort(), total = MODS.length + 1 + cafs.length; let done = 0; const step = s => say({ step: s, done: ++done, total });
  say({ step: 'Checking the game program', done: 0, total }); await (await mod('imp_intro.js')).executable(app);   // an encrypted App Store copy stops here, before the long part
  if (navigator.storage && navigator.storage.estimate) { const e = await navigator.storage.estimate(); if (e.quota && e.quota - e.usage < 270e6) throw new Error('This browser has only ' + Math.round((e.quota - e.usage) / 1e6) + ' MB free for this site. About 250 MB is needed. Private windows often have less.'); }
  say({ step: 'Pictures', done: 0, total }); const tex = await K.decodeImages(app), all = {}; step('Pictures');
  for (const m of MODS) { const f = await (await mod('imp/imp_' + m + '.js')).build(app, K, NEEDS_TEX.has(m) ? { tex } : {}); for (const k in f) all[k] = f[k]; step(LABEL[m]); }
  const te = new TextEncoder(), pack = build(Object.keys(all).map(k => ({ name: k, data: typeof all[k] === 'string' ? te.encode(all[k]) : all[k] }))); let mb = pack.length;
  await KStore.clear(); await KStore.put('pack', new Blob([pack]));
  for (const n of cafs) { const u = await app.read(n); mb += u.length; await KStore.put('audio/' + n, u.byteLength === u.buffer.byteLength ? u.buffer : u.slice().buffer); step('Music and sounds'); }
  await KStore.put('meta', { version: KStore.VERSION, audio: cafs.map(n => 'audio/' + n), files: Object.keys(all).length, bytes: mb, at: Date.now() });
  say({ ok: true, files: Object.keys(all).length, audio: cafs.length, mb: Math.round(mb / 1e6) });
}
onmessage = e => run(e.data).catch(err => say({ error: String((err && err.message) || err) }));
