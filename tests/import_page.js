// import.html end to end: the IPA goes in, the pack is built in a worker and stored in IndexedDB, then the menu and a stage run with every game file from the server blocked.
// node tests/import_page.js <decrypted.ipa>
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--autoplay-policy=no-user-gesture-required', '--use-gl=swiftshader', '--enable-unsafe-swiftshader'] }), c = await b.newContext({ viewport: { width: 1000, height: 600 } }), p = await c.newPage(); let bad = 0;
  const ok = (n, x, y) => { console.log((x ? 'ok   ' : 'FAIL ') + n + (y !== undefined ? '  ' + y : '')); if (!x) bad = 1; };
  const errs = [], asked = new Map(); p.on('pageerror', e => errs.push(e.message)); p.on('console', m => { if (m.type() === 'error' && !/Failed to load resource|ERR_FAILED/.test(m.text())) errs.push(m.text()); });
  const U = process.env.BASE || 'http://localhost:8123/', only = process.argv[3] ? process.argv[3].split(',') : null;
  if (process.env.BASE) { await p.goto(U + 'menu.html'); await p.waitForURL('**/import.html', { timeout: 8000 }).then(() => ok('the menu goes to the import page', true), () => ok('the menu goes to the import page', false)); }
  await p.goto(U + 'import.html');
  await p.setInputFiles('#file', { name: 'x.ipa', mimeType: 'application/zip', buffer: Buffer.from('hello') }); await p.waitForSelector('#err:not([hidden])'); ok('a wrong file is refused', /not an IPA/.test(await p.textContent('#err')));
  const t = Date.now(); await p.setInputFiles('#file', process.argv[2]); await p.waitForFunction(() => !document.getElementById('sDone').hidden || !document.getElementById('err').hidden, null, { timeout: 300000 });
  ok('the import finishes', await p.isVisible('#sDone'), ((Date.now() - t) / 1000).toFixed(1) + ' s, ' + (await p.textContent('#sum')) + (await p.textContent('#err')));
  await p.screenshot({ path: '/tmp/w/imp_done.png' });
  await c.route(/\/(data|models|ui|audio|tex|fonts)\//, r => { const u = new URL(r.request().url()).pathname; asked.set(u, (asked.get(u) || 0) + 1); r.abort(); });
  await p.addInitScript(() => { window.__st = []; const o = AudioBufferSourceNode.prototype.start; AudioBufferSourceNode.prototype.start = function (t) { if (this.buffer) __st.push([+this.buffer.duration.toFixed(2), this.buffer.numberOfChannels, this.loop]); return o.apply(this, arguments); }; });
  await p.goto(U + 'menu.html'); await p.waitForTimeout(3500); await p.mouse.click(5, 5); await p.waitForTimeout(300); await p.mouse.click(5, 5); await p.waitForTimeout(300); await p.mouse.click(5, 5); await p.waitForTimeout(2500); await p.screenshot({ path: '/tmp/w/imp_menu.png' });
  ok('the menu music plays', await p.evaluate(() => __st.some(q => q[0] > 5)), JSON.stringify(await p.evaluate(() => __st))); const left = await p.evaluate(() => [...document.querySelectorAll('*')].map(e => getComputedStyle(e).backgroundImage).filter(v => /url\("http/.test(v))); ok('every picture on the page comes from the import', !left.length, left.join(' ').slice(0, 200)); for (const q of [...asked.keys()]) if (q.startsWith('/ui/') && q.endsWith('.png')) asked.delete(q);   // the HTML names its pictures itself, the browser may ask before the import is mounted
  const quiet = w => { const l = [...asked.keys()].filter(q => !/GiOUJI_NS|TIRED_PUFF/.test(q)); ok(w + ' asks the server for no game file', !l.length, l.join(' ')); asked.clear(); }; quiet('menu');
  for (const q of ['stage=S001', 'stage=S007&mode=extra', 'stage=S021&mode=extra']) {
    await p.goto(U + 'game.html?' + q); await p.waitForTimeout(9000); await p.screenshot({ path: '/tmp/w/imp_' + q.slice(6, 10) + '.png' }); quiet(q);
  }
  if (process.env.BASE) { await c.unroute(/\/(data|models|ui|audio|tex|fonts)\//); await p.goto(U + 'menu.html'); await p.evaluate(() => navigator.serviceWorker.ready); await p.waitForTimeout(1500); await c.setOffline(true);
    await p.goto(U + 'menu.html?screen=stage'); await p.waitForTimeout(2500); ok('offline: the menu', await p.evaluate(() => document.querySelectorAll('#stTiles .tile, #stTiles > *').length > 5));
    await p.goto(U + 'game.html?stage=S002&mode=timeattack'); await p.waitForTimeout(8000); ok('offline: a stage runs', await p.evaluate(() => __kg.ready && __kg.frames > 5)); await p.screenshot({ path: '/tmp/w/imp_off.png' }); await c.setOffline(false); }
  ok('no page errors', !errs.length, errs.slice(0, 6).join(' | ')); await b.close(); process.exit(bad);
})();
