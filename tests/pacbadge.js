const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 962, height: 720 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.goto('http://localhost:8123/game.html?stage=S007&mode=extra'); await p.waitForTimeout(6000);
  const r = await p.evaluate(() => { const o = S.objs.find(o => o.n === 'COCKIE'); S.pos[0] = o.pos[0]; S.pos[2] = o.pos[2]; S.pos[1] = S.diam / 2 + 2; S.v = [0, 0]; return { has: !!S.info['COCKIE'], info: S.info['COCKIE'] && Object.keys(S.info['COCKIE']), label: S.info['COCKIE'] && S.info['COCKIE'].label }; });
  console.log(r); await p.waitForTimeout(1500);
  console.log('lastPick', await p.evaluate(() => lastPick && lastPick.label), 'score', await p.evaluate(() => EX.score));
  await p.screenshot({ path: '/tmp/cam/pacbadge.png' }); console.log(errs); await b.close();
})();
