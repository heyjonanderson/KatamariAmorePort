const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  for (const st of process.argv.slice(2)) {
    for (const [W,H] of [[962,720],[1920,1080]]) {
      const p = await b.newPage({ viewport: { width: W, height: H } });
      await p.goto('http://localhost:8123/game.html?stage=' + st + '&mode=timeattack&nodemo=1');
      await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame >= 0 && G.ready, null, { timeout: 90000 }).catch(() => {});
      await p.waitForTimeout(2500);
      const r = await p.evaluate(() => ({ e: cam.e * 180 / Math.PI, idx: cam.idx, back: cam.back, up: cam.up, ahead: cam.ahead, L: cam.L, diam: S.diam, frame: S.frame, pos: S.pos.map(v => +v.toFixed(1)), side: typeof CAMSIDE !== 'undefined' ? CAMSIDE : null, opt: JSON.stringify(OPT) }));
      console.log(st, W, H, JSON.stringify(r)); await p.close();
    }
  }
  await b.close();
})();
