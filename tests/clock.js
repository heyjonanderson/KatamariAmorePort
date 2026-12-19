// Clock (Nonny 12/18): Classic shows whole minutes and sweeps the hand slowly to the red wedge; Amore shows minutes minus one and turns once a minute
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }); let bad = 0; const ok = (n, c) => { console.log((c ? 'ok   ' : 'FAIL ') + n); if (!c) bad++; };
  const p = await b.newPage({ viewport: { width: 700, height: 460 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.goto('http://localhost:8123/game.html?stage=S001&mode=timeattack&nodemo=1'); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame >= 0, null, { timeout: 60000 });
  const r = await p.evaluate(() => { const T = 180, f = (el, bk) => ({ d: clockDigit(T - el, bk), t: clockTurn(el, T - el, T, bk) });
    return { c0: f(0, 0), c60: f(60, 0), c119: f(119.9, 0), c120: f(120, 0), c150: f(150, 0), a0: f(0, 1), a59: f(59, 1), a60: f(60, 1), a119: f(119, 1), a120: f(120, 1), wedge: CLOCK_WEDGE, am: PRESETS.amore[1].bkclock, cl: !!PRESETS.classic[1].bkclock, ez: PRESETS.easy[1].bkclock, ks: PRESETS.amore[1].kbsmooth }; });
  console.log(JSON.stringify(r));
  ok('Classic: 03 at the start of a 3 minute stage', r.c0.d === 3 && r.c0.t === 0 && r.c60.d === 2 && r.c119.d === 2);
  ok('Classic: the hand reaches the wedge start when the last minute begins, then seconds', r.c120.d === 60 && r.c120.t === 0 && Math.abs(r.c119.t - r.wedge) < 0.01);
  ok('Classic: hand half way at half of the sweep', Math.abs(r.c60.t - r.wedge / 2) < 1e-9);
  ok('Classic: last minute is a full turn in a minute', Math.abs(r.c150.t - 0.5) < 1e-9 && r.c150.d === 30);
  ok('Amore: 02 at the start of 3 minutes, 01 in the second, then seconds', r.a0.d === 2 && r.a59.d === 2 && r.a60.d === 1 && r.a119.d === 1 && r.a120.d === 60);
  ok('Amore: one turn a minute', Math.abs(r.a59.t - 59 / 60) < 1e-9 && r.a60.t === 0);
  ok('presets: Amore and Easy on, Classic off, smooth keys off in Amore', r.am && r.ez && !r.cl && !r.ks);
  ok('no page errors', errs.length === 0); await b.close(); process.exit(bad ? 1 : 0);
})();
