const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 962, height: 720 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.goto('http://localhost:8123/menu.html?screen=stage&pack=1&unlock=all&nodemo=1'); await p.waitForTimeout(1500);
  await p.evaluate(async () => { await brief(5); });
  await p.waitForTimeout(6000); const t = await p.evaluate(() => document.querySelector('#kDlg .t').textContent);
  console.log(JSON.stringify(t)); await p.screenshot({ path: '/tmp/cam/kingwrap2.png' });
  const r = await p.evaluate(() => { const d = document.getElementById('kDlg'), t = d.querySelector('.t'), a = d.getBoundingClientRect(), r = document.createRange(); r.selectNodeContents(t); const c = r.getBoundingClientRect(); return c.right <= a.right && c.bottom <= a.bottom; });
  console.log(r ? 'PASS inside' : 'FAIL outside', errs); await b.close();
})();
