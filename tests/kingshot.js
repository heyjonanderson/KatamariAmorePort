const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 962, height: 720 } });
  await p.goto('http://localhost:8123/menu.html?screen=stage&pack=1&unlock=all'); await p.waitForTimeout(1500);
  await p.evaluate(() => { show('sKing'); const d = document.getElementById('kDlg'); d.querySelector('.t').textContent = 'Today you will have a nice roll around Western Europe.'; });
  for (let i = 0; i < 3; i++) { await p.waitForTimeout(i ? 700 : 150); await p.screenshot({ path: '/tmp/cam/king_port_' + i + '.png' }); }
  await b.close();
})();
