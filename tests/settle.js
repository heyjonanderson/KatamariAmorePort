// P8 (A205): with the Start-at-rest switch the ball is still on the ground at the first frame of S012; without it the old start fall is still going
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }); let bad = 0; const ok = (n, c) => { console.log((c ? 'ok   ' : 'FAIL ') + n); if (!c) bad++; };
  for (const on of [true, false]) {
    const p = await b.newPage({ viewport: { width: 700, height: 460 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
    await p.goto('http://localhost:8123/game.html?stage=S012&mode=story&nodemo=1');
    await p.evaluate(on => { const o = JSON.parse(localStorage.getItem('kam_opt') || '{}'); o.settle = on ? 1 : 0; localStorage.setItem('kam_opt', JSON.stringify(o)); }, on);
    await p.reload(); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame >= 0 && S.pos, null, { timeout: 60000 });
    const r = await p.evaluate(() => { const y0 = S.pos[1], g0 = S.grounded, v0 = S.vy; for (let i = 0; i < 8; i++) KSim.step(S, { fwd: 0, turn: 0 }); return { g0, v0, moved: Math.abs(S.pos[1] - y0) }; });
    console.log(on ? 'on ' : 'off', JSON.stringify(r));
    if (on) ok('on: at rest at the first frame, does not move over 8 frames', r.g0 && Math.abs(r.v0) < 1e-3 && r.moved < 0.01);
    else ok('off: still falling or bouncing at the first frame (the old behaviour)', !r.g0 || Math.abs(r.v0) > 1e-3 || r.moved > 0.01);
    ok('no page errors', errs.length === 0); await p.close();
  }
  await b.close(); process.exit(bad ? 1 : 0);
})();
