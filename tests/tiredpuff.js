// A210: Nonny's tired puff sprite loads and is drawn next to the HUD prince while the dash is forbidden. Needs a server on :8123.
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 900, height: 600 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.goto('http://localhost:8123/game.html?stage=S001&nodemo=1'); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5 && UI.OUJIPUFF, null, { timeout: 60000 });
  const loaded = await p.evaluate(() => UI.OUJIPUFF.width === 56 && UI.OUJIPUFF.height === 75);
  await p.evaluate(() => { const o = KSim.step; KSim.step = (s, i) => { const r = o(s, i); s.dashCool = 200; return r; }; });
  for (let i = 0; i < 6; i++) { await p.waitForTimeout(200); await p.screenshot({ path: '/tmp/cam/puff_on' + i + '.png', clip: { x: 600, y: 330, width: 300, height: 270 } }); }
    await b.close();
  const ok = loaded && !errs.length; console.log({ loaded, errs }); console.log(ok ? 'ok' : 'FAIL'); process.exit(ok ? 0 : 1);
})();
