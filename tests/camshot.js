const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  for (const st of process.argv.slice(2)) {
    const p = await b.newPage({ viewport: { width: +(process.env.VW||962), height: +(process.env.VH||720) } });
    await p.goto('http://localhost:8123/game.html?stage=' + st + '&mode=timeattack&nodemo=1');
    await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame >= 0 && G.ready, null, { timeout: 90000 }).catch(() => {});
    await p.waitForTimeout(2500);
    await p.screenshot({ path: '/tmp/cam/port_' + st + '.png' }); await p.close();
  }
  await b.close();
})();
