// A205: path followers are at the start of their curve on the first frame (the stage-start settle used to move them on)
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }); let bad = 0; const ok = (n, c) => { console.log((c ? 'ok   ' : 'FAIL ') + n); if (!c) bad++; };
  const p = await b.newPage({ viewport: { width: 700, height: 460 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  for (const st of ['S001', 'S002', 'S012']) {
    await p.goto('http://localhost:8123/game.html?stage=' + st + '&mode=story&nodemo=1'); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.pos && S.objs, null, { timeout: 60000 });
    const r = await p.evaluate(() => { const m = S.objs.filter(o => o.path && o.state === 'map'); return { n: m.length, t0: m.every(o => o.path.t === 0), at0: m.every(o => { const sp = KSim.splineAt(o.path.pts, 0); return Math.hypot(o.pos[0] - sp.pos[0], o.pos[1] - sp.pos[1], o.pos[2] - sp.pos[2]) < 1e-6; }) }; });
    console.log(st, JSON.stringify(r)); ok(st + ': followers start at t 0', r.t0 && r.at0);
  }
  ok('no page errors', errs.length === 0); await b.close(); process.exit(bad ? 1 : 0);
})();
