// Keep touch buttons (A202): with the switch off a key or pad hides the dash and turn buttons, with it on they stay; the HUD scale grows on a big window and stays 1 on a phone
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }); let bad = 0; const ok = (n, c, x) => { console.log((c ? 'ok   ' : 'FAIL ') + n + (x ? ' ' + JSON.stringify(x) : '')); if (!c) bad++; };
  for (const keep of [false, true]) {
    const p = await b.newPage({ viewport: { width: 1600, height: 900 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
    await p.addInitScript(k => { localStorage.setItem('kam_opt', JSON.stringify(k ? { keeptouch: 1 } : { perfect: 1 })); }, keep);
    await p.goto('http://localhost:8123/game.html?stage=S001&mode=timeattack&nodemo=1'); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 });
    const vis = () => p.evaluate(() => ({ turn: getComputedStyle($('bTurn')).display !== 'none', help: getComputedStyle($('help')).display !== 'none' }));
    ok('buttons visible before use (keep=' + keep + ')', (await vis()).turn);
    await p.keyboard.down('KeyW'); await p.waitForTimeout(250); await p.keyboard.up('KeyW');
    const v = await vis(); ok('after a key press the buttons are ' + (keep ? 'still shown' : 'hidden'), v.turn === keep, v); ok('help text hides after the first key', !v.help, v);
    const lab = await p.evaluate(() => { setPause(true); PM.page('Controls'); const e = $('pO_keeptouch'), r = [e.textContent, e.getAttribute('aria-checked')]; setPause(false); return r; }); ok('option in the menu', /touch buttons/i.test(lab[0]) && lab[1] === String(!!keep), lab);
    if (!keep) { const us = await p.evaluate(() => +getComputedStyle(document.documentElement).getPropertyValue('--us')); ok('HUD scale grows on a 1600x900 window', us > 1.2 && us < 1.4, us); }
    ok('no page errors', errs.length === 0, errs.slice(0, 2)); await p.close();
  }
  const q = await b.newPage({ viewport: { width: 844, height: 390 } }); await q.goto('http://localhost:8123/game.html?stage=S001&mode=timeattack&nodemo=1'); await q.waitForTimeout(500);
  ok('HUD scale is 1 on a phone', await q.evaluate(() => +getComputedStyle(document.documentElement).getPropertyValue('--us')) === 1);
  await b.close(); process.exit(bad ? 1 : 0);
})();
