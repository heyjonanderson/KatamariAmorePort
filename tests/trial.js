const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const run = async (q) => { const p = await b.newPage({ viewport: { width: 700, height: 460 } }); p.on('pageerror', e => console.log('ERR', e.message));
    await p.goto('http://localhost:8123/game.html?stage=S001&' + q); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 });
    const r = await p.evaluate(() => ({ lim: S.timeLimit, n: S.objs.length, start: +S.diam.toFixed(2), mode: MODE, trial: TRIAL })); await p.close(); return r; };
  console.log('trial', JSON.stringify(await run('mode=trial&nodemo=1')));
  console.log('ta   ', JSON.stringify(await run('mode=timeattack')));
  const p = await b.newPage({ viewport: { width: 760, height: 520 } }); p.on('pageerror', e => console.log('ERR', e.message));
  await p.goto('http://localhost:8123/menu.html?screen=mode&pack=1'); await p.waitForTimeout(2500); await p.screenshot({ path: '/tmp/w/modes.png' });
  console.log(await p.evaluate(() => [...document.querySelectorAll('#mBtns .btn')].map(x => x.textContent)));
  await b.close();
})();
