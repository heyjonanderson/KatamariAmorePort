// Galaga ships that shake in place (tester clip 4cILdxrzU2k): a ship whose previous position is stale slides from it to its place again on every sim frame
const { chromium } = require('playwright');
(async () => { const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }), p = await b.newPage({ viewport: { width: 500, height: 350 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.goto('http://localhost:8123/game.html?stage=S021&mode=extra&nodemo=1&unlock=all'); await p.waitForFunction(() => typeof GAL !== 'undefined' && GAL && S && S.frame > 5, null, { timeout: 60000 });
  const r = await p.evaluate(async () => { const seen = {}; let last = -1, n = 0; const t0 = performance.now();
    while (performance.now() - t0 < 25000) { await new Promise(q => setTimeout(q, 5)); if (S.frame === last) continue; last = S.frame; n++;
      S.objs.forEach((o, i) => { if (i > 142 || o.state !== 'map' || !o.ppos) return; const key = o.pos.concat(o.ppos).map(v => v.toFixed(4)).join(), s = seen[i] = seen[i] || { k: '', run: 0, max: 0, d: 0 }; const d = Math.hypot(o.pos[0] - o.ppos[0], o.pos[2] - o.ppos[2]); if (key === s.k && d > 0.01) { s.run++; if (s.run > s.max) { s.max = s.run; s.d = d; } } else s.run = 0; s.k = key; }); }
    return { frames: n, stale: Object.entries(seen).filter(([, s]) => s.max > 3).map(([i, s]) => [+i, S.objs[i].n, s.max, +s.d.toFixed(2)]) }; });
  console.log(JSON.stringify(r).slice(0, 900), errs); await b.close(); process.exit(r.stale.length || errs.length ? 1 : 0); })();
