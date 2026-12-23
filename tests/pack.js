// Step 1 of the native plan: the pack format and the data layer. (1) round trip, (2) the game and the menu run from a pack alone: a server that answers 404 for data/, audio/ and ui/ and serves only the pack.
// Needs playwright. Builds the pack to /tmp/kpk_test.kpk with tools/mkpack.js.
const fs = require('fs'), path = require('path'), http = require('http'), cp = require('child_process'), root = path.join(__dirname, '..');
const P = require('../pack.js'); let bad = 0; const chk = (c, m) => { console.log(c ? 'ok  ' : 'FAIL', m); if (!c) bad++; };
(async () => {
  // 1. format
  const a = P.build([{ name: 'data/b.json', data: Buffer.from('{"x":2}') }, { name: 'audio/a.m4a', data: new Uint8Array([1, 2, 3, 4]) }, { name: 'ui/é.png', data: new Uint8Array(0) }]);
  const same = P.build([{ name: 'ui/é.png', data: new Uint8Array(0) }, { name: 'audio/a.m4a', data: new Uint8Array([1, 2, 3, 4]) }, { name: 'data/b.json', data: Buffer.from('{"x":2}') }]);
  chk(Buffer.compare(Buffer.from(a), Buffer.from(same)) === 0, 'same files in any order give the same bytes');
  const o = await P.open(a.buffer.slice(a.byteOffset, a.byteOffset + a.byteLength)), ob = await P.open(new Blob([a]));
  for (const pk of [o, ob]) chk(pk.names().join() === 'audio/a.m4a,data/b.json,ui/é.png' && (await pk.read('audio/a.m4a')).byteLength === 4 && new Uint8Array(await pk.read('audio/a.m4a'))[3] === 4 && pk.size('ui/é.png') === 0 && Buffer.from(await pk.read('data/b.json')).toString() === '{"x":2}', 'open from buffer and from Blob');
  let e1 = null; try { await o.read('nope'); } catch (e) { e1 = e; } chk(!!e1, 'a missing name throws');
  let e2 = null; try { await P.open(new Uint8Array(20)); } catch (e) { e2 = e; } chk(!!e2, 'bad magic throws');
  let e3 = null; try { P.build([{ name: 'x', data: new Uint8Array(1) }, { name: 'x', data: new Uint8Array(1) }]); } catch (e) { e3 = e; } chk(!!e3, 'duplicate names throw');
  let e4 = null; try { await P.open(a.slice(0, 20)); } catch (e) { e4 = e; } chk(!!e4, 'a cut off index throws');
  // 2. the game from a pack alone
  cp.execFileSync('node', [path.join(root, 'tools', 'mkpack.js'), '/tmp/kpk_test.kpk'], { stdio: 'inherit' });
  const real = await P.open(fs.readFileSync('/tmp/kpk_test.kpk').buffer.slice(0)); chk(real.has('data/S001/play.json') && real.has('ui/GAMEDT2x/GiOUJI.png') && real.names().some(n => n.startsWith('audio/')), 'full pack has data, ui and audio');
  for (const n of ['data/S001/play.json', 'ui/GAMEDT2x/GiOUJI.png', 'audio/' + real.names().find(n => n.startsWith('audio/')).slice(6)]) chk(Buffer.compare(Buffer.from(await real.read(n)), fs.readFileSync(path.join(root, n))) === 0, 'bytes match the file: ' + n);
  const blocked = [], types = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css', '.kpk': 'application/octet-stream' };
  const srv = http.createServer((q, r) => { const u = decodeURIComponent(q.url.split('?')[0]); if (/^\/(data|audio|ui)\//.test(u)) { blocked.push(u); r.writeHead(404); return r.end(); } const f = u === '/pack.kpk' ? '/tmp/kpk_test.kpk' : path.join(root, u === '/' ? 'index.html' : u); if (!fs.existsSync(f) || !fs.statSync(f).isFile()) { r.writeHead(404); return r.end(); } r.writeHead(200, { 'content-type': types[path.extname(f)] || 'application/octet-stream' }); fs.createReadStream(f).pipe(r); });
  await new Promise(ok => srv.listen(8125, ok));
  const { chromium } = require('playwright'); const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist', '--autoplay-policy=no-user-gesture-required'] });
  const g = await b.newPage({ viewport: { width: 900, height: 600 } }); const errs = []; g.on('pageerror', e => errs.push(e.message));
  await g.goto('http://localhost:8125/game.html?stage=S001&kpk=pack.kpk'); await g.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 30, null, { timeout: 90000 });
  const st = await g.evaluate(() => ({ hits: KData.stats().hits, misses: KData.stats().misses, hudImg: !!(UI.OUJI && UI.OUJI.width), objs: S.objs.length }));
  console.log('game', JSON.stringify(st), 'errors', errs.length, 'blocked requests', blocked.length);
  chk(st.hits > 20 && st.misses <= 1 && st.objs > 100 && !errs.length, 'game runs from the pack (every file read came from it, but for the crash star, which is ours and ships beside it)');
  chk(blocked.filter(u => !u.startsWith('/ui/')).length === 0, 'no data/ or audio/ request reached the server: ' + blocked.filter(u => !u.startsWith('/ui/')).slice(0, 3));
  blocked.length = 0;
  const m = await b.newPage({ viewport: { width: 900, height: 600 } }); const merrs = []; m.on('pageerror', e => merrs.push(e.message));
  await m.goto('http://localhost:8125/menu.html?kpk=pack.kpk'); await m.waitForTimeout(6000);
  const ms = await m.evaluate(() => ({ hits: KData.stats().hits, misses: KData.stats().misses, blobBg: [...document.querySelectorAll('[style*="url("]')].filter(e => e.getAttribute('style').includes('blob:')).length, rawBg: [...document.querySelectorAll('[style*="url("]')].filter(e => /url\(["']?ui\//.test(e.getAttribute('style'))).length }));
  console.log('menu', JSON.stringify(ms), 'errors', merrs.length, 'blocked', blocked.length, blocked.slice(0, 4));
  chk(ms.hits > 0 && ms.blobBg > 0 && ms.rawBg === 0 && !merrs.length, 'menu texts and CSS images come from the pack');
  await b.close(); srv.close(); process.exit(bad ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
