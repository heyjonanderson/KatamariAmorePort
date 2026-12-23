// The port's own texts follow the chosen language: menu, settings, help, stop button, results, import page. Lists every English text left on screen that is not a key (lang.js)
const { chromium } = require('playwright');
(async () => { const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader'] }); let bad = 0; const U = 'http://localhost:8123/', seen = {};
  for (const L of ['en', 'fr', 'de', 'it', 'es', 'ja']) for (const vp of L === 'de' || L === 'ja' ? [[1000, 600], [740, 360]] : [[1000, 600]]) {
    const c = await b.newContext({ viewport: { width: vp[0], height: vp[1] }, hasTouch: vp[0] < 800 }), p = await c.newPage(), errs = []; p.on('pageerror', e => errs.push(e.message)); await p.addInitScript(l => localStorage.setItem('kl_lang', l), L);
    const T = async () => p.evaluate(() => { const o = []; const w = document.createTreeWalker(document.body, 4); let n; while ((n = w.nextNode())) { const e = n.parentElement; if (!/^(SCRIPT|STYLE|TEXTAREA|OPTION)$/.test(e.tagName) && n.nodeValue.trim() && e.getClientRects().length) o.push(n.nodeValue.trim()); } return o; });
    const all = []; const wide = async w => { const o = await p.evaluate(() => [...document.querySelectorAll('button,.small,.flag,h1,b,p')].filter(e => { const r = e.getBoundingClientRect(); return r.width && (r.left < -1 || r.right > innerWidth + 1); }).map(e => e.textContent.slice(0, 40))); if (o.length) { console.log('  off screen', L, vp, w, o); bad = 1; } };
    await p.goto(U + 'import.html'); await p.waitForTimeout(300); all.push(...await T()); await wide('import'); await p.screenshot({ path: `/tmp/w/l_${L}_${vp[0]}_import.png` });
    await p.goto(U + 'menu.html?screen=stage'); await p.waitForTimeout(1800); all.push(...await T()); await wide('stage'); await p.screenshot({ path: `/tmp/w/l_${L}_${vp[0]}_stage.png` });
    await p.goto(U + 'game.html?stage=S001&mode=eternal'); await p.waitForTimeout(3500); all.push(...await T()); await p.evaluate(() => document.getElementById('bPause').click()); await p.waitForTimeout(900); all.push(...await T()); await wide('pause'); await p.screenshot({ path: `/tmp/w/l_${L}_${vp[0]}_pause.png` });
    seen[L] = new Set([...(seen[L] || []), ...all]); if (errs.length) { bad = 1; console.log(L, errs); } await c.close();
  }
  for (const L of ['fr', 'de', 'it', 'es', 'ja']) console.log(L, 'same as English:', [...seen[L]].filter(t => seen.en.has(t) && /[a-z]{3}/i.test(t)).join(' | '));
  await b.close(); process.exit(bad); })();
