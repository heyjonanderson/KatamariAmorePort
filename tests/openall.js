// R2-23: "Open all stages" also opens the extra stage of each pack. Needs playwright and a server on :8123
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader'] }); let bad = 0;
  for (const [label, opt, q] of [['locked', null, ''], ['openAll', { openAll: true }, ''], ['?unlock=all', null, '?unlock=all']]) {
    const p = await b.newPage(); const errs = []; p.on('pageerror', e => errs.push(e.message));
    await p.addInitScript(o => { try { localStorage.clear(); if (o) localStorage.setItem('kam_opt', JSON.stringify(o)); } catch (e) {} }, opt);
    await p.goto('http://localhost:8123/menu.html' + q); await p.waitForTimeout(800);
    const r = await p.evaluate(() => [1, 2, 3].map(k => { pack = k; stageScreen(); const e = document.getElementById('stExtra'); return e.className.includes('off') ? 'locked' : 'open'; }));
    const open = await p.evaluate(() => document.getElementById('stOpen').textContent);
    console.log(label, JSON.stringify(r), '|', open, errs.length ? errs : '');
    const want = label === 'locked' ? 'locked' : 'open';
    if (r.some(v => v !== want) || errs.length) bad++;
    await p.close();
  }
  await b.close(); console.log(bad ? 'FAIL' : 'ok'); process.exit(bad ? 1 : 0);
})();
