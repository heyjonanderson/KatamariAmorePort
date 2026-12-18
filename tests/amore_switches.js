// Amore switches (A198): Royal Warp freezes the world while dark then clears, mode text, pick tag at the left
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }); let bad = 0; const ok = (n, c) => { console.log((c ? 'ok   ' : 'FAIL ') + n); if (!c) bad++; };
  const p = await b.newPage({ viewport: { width: 700, height: 460 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.goto('http://localhost:8123/game.html?stage=S001&mode=timeattack&nodemo=1'); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 });
  ok('Amore has the new switches', await p.evaluate(() => ['combo3', 'modetext', 'pickleft', 'royalwarp'].every(k => OPT[k])));
  ok('Classic clears them', await p.evaluate(() => { applyPreset('classic', false); const r = ['combo3', 'modetext', 'pickleft', 'royalwarp'].every(k => !OPT[k]); applyPreset('amore', false); return r; }));
  ok('mode text', await p.evaluate(() => modeTxt() === 'Grow large within the time limit'));
  await p.evaluate(() => { S.pos[1] = -500; }); await p.waitForFunction(() => warp && warp.ph === 1, null, { timeout: 5000 });
  const f0 = await p.evaluate(() => S.frame); await p.waitForTimeout(400); const f1 = await p.evaluate(() => S.frame);
  ok('world frozen while dark', f1 === f0);
  await p.waitForFunction(() => warp && warp.ph === 2, null, { timeout: 15000 }); ok('bubble phase', true);
  await p.waitForFunction(() => warp === null, null, { timeout: 30000 }); ok('warp clears', true);
  ok('no page errors', errs.length === 0); await b.close(); process.exit(bad ? 1 : 0);
})();
