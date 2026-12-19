const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const errs = [];
  for (const lang of ['fr', 'ja', 'de']) {
    const p = await b.newPage({ viewport: { width: 962, height: 720 } }); p.on('pageerror', e => errs.push(e.message));
    await p.goto('http://localhost:8123/menu.html?screen=stage&pack=1&unlock=all');
    await p.evaluate(l => { localStorage.setItem('kl_lang', l); localStorage.setItem('kam_col', JSON.stringify({ ach: {}, extra: [0, 0, 0], alb: { S001: { 'Red Pushpin': 1, 'Button': 2 } } })); }, lang);
    await p.reload(); await p.waitForTimeout(1500); await p.click('#stAlb'); await p.waitForTimeout(500);
    await p.screenshot({ path: `/tmp/cam/alb_${lang}_0.png` });
    await p.click('#abLst .abbtn:nth-child(1)'); await p.waitForTimeout(300); await p.click('#abLst .abbtn:nth-child(1)');
    await p.waitForFunction(() => document.querySelectorAll('#abBtns .abbtn').length === 6, null, { timeout: 15000 }); await p.waitForTimeout(1200);
    await p.screenshot({ path: `/tmp/cam/alb_${lang}_1.png` }); await p.close();
  }
  console.log(errs); await b.close();
})();
