// Collection (A228): the extra stage is the seventh entry, items not rolled up show the original's question mark, and an extra stage run fills its pages
const { chromium } = require('playwright');
(async () => { const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader'] }); let bad = 0; const ok = (n, x, y) => { console.log((x ? 'ok   ' : 'FAIL ') + n + '  ' + (y === undefined ? '' : JSON.stringify(y))); if (!x) bad = 1; };
  const c = await b.newContext({ viewport: { width: 960, height: 640 } }), p = await c.newPage(); p.on('pageerror', e => ok('no error', false, e.message)); const U = 'http://localhost:8123/';
  for (const [st, pack, want] of [['S007', 1, 2], ['S014', 2, 5], ['S021', 3, 1]]) {
    await p.goto(U + 'game.html?stage=' + st + '&mode=extra'); await p.waitForFunction(() => window.__kg && __kg.ready && S && S.frame > 3, null, { timeout: 90000 });
    const got = await p.evaluate(() => { const n = Object.keys(S.info).filter(k => S.info[k].label).slice(0, 2); for (const k of n) collect(k); S.won = true; saveAlbum(); return n.map(k => S.info[k].label); });
    await p.goto(U + 'menu.html?screen=stage&pack=' + pack); await p.waitForTimeout(1200); await p.evaluate(() => document.getElementById('stAlb').click()); await p.waitForTimeout(200);
    await p.evaluate(i => document.querySelectorAll('#abLst .abbtn')[i].click(), pack - 1); await p.waitForTimeout(200); const l = await p.evaluate(() => [...document.querySelectorAll('#abLst .abbtn')].map(e => e.textContent)); ok(st + ' seven entries', l.length === 7, l[6]);
    if (pack === 1) await p.screenshot({ path: '/tmp/w/alb_list.png' }); await p.evaluate(() => document.querySelectorAll('#abLst .abbtn')[6].click()); await p.waitForTimeout(1500);
    const r = await p.evaluate(() => ({ pg: document.getElementById('abPg').textContent, t: [...document.querySelectorAll('#abBtns .abbtn')].map(e => e.textContent), got: albSt.items.filter(i => i.got).map(i => i.label) })); ok(st + ' pages and names', r.pg.endsWith('/ ' + want) && got.length > 0 && r.got.length === new Set(got).size && r.t.includes('\uFF1F'), { ...r, run: got }); await p.screenshot({ path: '/tmp/w/alb_' + st + '.png' });
  }
  await b.close(); process.exit(bad); })();
