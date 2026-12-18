// A186: Kuma (S014): touching the Heihachi statue freezes the timer and the ball's controls, and the score is the tricks plus 50 per whole second left (24750 = 17600 + 143 x 50, original video). Needs playwright and a server on :8123.
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 900, height: 600 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.goto('http://localhost:8123/game.html?stage=S014&mode=extra'); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 });
  const r = await p.evaluate(async () => {
    EX.tek = [8, 8, 8, 10, 10, 10]; S.frame = Math.round(156.4 * KSim.FPS);
    const h = S.objs.find(o => o.n === 'HEIHACHI'); if (!h) return { err: 'no statue' };
    S.pos = [h.pos[0], h.pos[1] + 5, h.pos[2]]; S.diam = Math.max(S.diam, 2 * h.maxlen);
    for (let i = 0; i < 200 && !EX.hit; i++) await new Promise(r => setTimeout(r, 20));
    const f0 = tFrame(); await new Promise(r => setTimeout(r, 600));
    return { hit: EX.hit, score: EX.score, tech: EX.tech, frozen: tFrame() === f0, freezeF: EX.freezeF, limit: S.timeLimit };
  });
  await b.close(); console.log(JSON.stringify(r), errs.join('|'));
  const ok = r.hit && r.tech === 17600 && r.score === 24750 && r.frozen && !errs.length;
  console.log(ok ? 'ok' : 'FAIL'); process.exit(ok ? 0 : 1);
})();
