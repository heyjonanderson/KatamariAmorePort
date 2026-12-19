const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 962, height: 720 } });
  const errs = []; p.on('pageerror', e => errs.push(String(e)));
  for (const pk of [1, 2, 3]) {
    await p.goto('http://localhost:8123/menu.html?screen=stage&pack=' + pk + '&unlock=all'); await p.waitForTimeout(1500);
    await p.evaluate(() => { pack = pack || 1; });
    await p.evaluate(pk => { window.pack = pk; }, pk);
    const ok = await p.evaluate(async () => { try { await briefExtra(); return true; } catch (e) { return String(e); } });
    await p.waitForTimeout(400); await p.screenshot({ path: '/tmp/cam/xb_' + pk + '.png' });
    console.log(pk, ok);
  }
  console.log('errs', errs);
  await b.close();
})();
