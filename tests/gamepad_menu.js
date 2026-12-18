const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch(); let bad = 0; const ok = (n, c, x) => { console.log((c ? 'ok   ' : 'FAIL ') + n + (x ? ' ' + JSON.stringify(x) : '')); if (!c) bad++; };
  const p = await b.newPage({ viewport: { width: 760, height: 520 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.addInitScript(() => { window.__gp = { axes: [0, 0, 0, 0], buttons: Array.from({ length: 17 }, () => ({ pressed: false, value: 0 })), connected: true, id: 'fake', mapping: 'standard' }; navigator.getGamepads = () => [window.__gp]; });
  const tap = async i => { await p.evaluate(i => { __gp.buttons[i] = { pressed: true, value: 1 }; }, i); await p.waitForTimeout(120); await p.evaluate(i => { __gp.buttons[i] = { pressed: false, value: 0 }; }, i); await p.waitForTimeout(250); };
  await p.goto('http://localhost:8123/menu.html?screen=mode&pack=1&nodemo=1'); await p.waitForTimeout(2500);
  await tap(13); const f1 = await p.evaluate(() => (document.querySelector('.padfocus') || {}).textContent); await tap(13); const f2 = await p.evaluate(() => (document.querySelector('.padfocus') || {}).textContent);
  ok('D-pad moves focus down the mode list', !!f1 && !!f2 && f1 !== f2, { f1, f2 });
  await tap(0); await p.waitForTimeout(800); ok('A picks a mode and shows the King', await p.evaluate(() => document.querySelector('.scr.on').id === 'sKing'));
  ok('no page errors', errs.length === 0, errs.slice(0, 2)); await b.close(); process.exit(bad ? 1 : 0);
})();
