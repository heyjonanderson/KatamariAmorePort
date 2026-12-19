const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 962, height: 720 } });
  await p.goto('http://localhost:8123/menu.html?screen=stage&pack=1&unlock=all'); await p.waitForTimeout(1500);
  const r = await p.evaluate(() => { show('sKing'); const d = document.getElementById('kDlg'), t = d.querySelector('.t'); t.textContent = "Ever since We found out about the big golden\nmask, We've been so anxious to try it on,\nWe've been losing sleep! It's ruining\nOur skin!"; const a = d.getBoundingClientRect(), r = document.createRange(); r.selectNodeContents(t); const c = r.getBoundingClientRect(); return { box: [a.left, a.top, a.right, a.bottom].map(Math.round), text: [c.left, c.top, c.right, c.bottom].map(Math.round) }; });
  console.log(JSON.stringify(r)); await p.screenshot({ path: '/tmp/cam/kingwrap.png' });
  console.log(r.text[0] >= r.box[0] && r.text[2] <= r.box[2] && r.text[3] <= r.box[3] ? 'PASS inside' : 'FAIL outside'); await b.close();
})();
