// Every Collection item of every stage must show a picture once it is collected (tester 2026-12-18: the Cell Phone had none). node tests/thumbs.js [stage index 0..5] [pack]
const { chromium } = require('playwright');
(async () => { const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }), p = await b.newPage(); const errs = []; p.on('pageerror', e => errs.push(e.message)); let bad = 0;
  await p.goto('http://localhost:8123/menu.html?nodemo=1&unlock=all'); await p.waitForFunction(() => typeof albItems === 'function' && window.KThumb && KText.group('SELECT_MODE').length, null, { timeout: 60000 });
  for (const pk of process.argv[3] ? [+process.argv[3]] : [1, 2, 3]) for (const si of process.argv[2] ? [+process.argv[2]] : [0, 1, 2, 3, 4, 5]) {
    const r = await p.evaluate(async ([pk, si]) => { pack = pk; await albItems(si); const out = [], cv = $('abPic'); let n = 0;
      for (let i = 0; i < albSt.items.length; i++) { albSt.items[i].got = true; albSt.sel = i; await albDraw(); n++; const c = document.createElement('canvas'); c.width = cv.width; c.height = cv.height; const g = c.getContext('2d'); g.drawImage(cv, 0, 0); const d = g.getImageData(0, 0, c.width, c.height).data; let q = 0; for (let j = 3; j < d.length; j += 4) if (d[j] > 20) q++; if (q < 30) out.push([albSt.items[i].name, albSt.items[i].model, q]); } return { st: albSt.st, n, out }; }, [pk, si]);
    if (r.out.length) bad++; console.log(r.st, r.n, 'items, empty:', JSON.stringify(r.out).slice(0, 400)); }
  if (errs.length) { bad++; console.log(errs.slice(0, 3)); } await b.close(); process.exit(bad ? 1 : 0); })();
