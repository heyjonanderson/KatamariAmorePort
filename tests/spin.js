// The ball's spin between two steps, drawn at 120 pictures a second: it has to turn a little in every picture, and a full step has to give exactly the simulation's rotation (A245)
const { chromium } = require('playwright'), assert = require('assert');
(async () => {
  const b = await chromium.launch(), p = await (await b.newContext({ viewport: { width: 960, height: 640 } })).newPage(), errs = []; p.on('pageerror', e => errs.push(e.message)); await p.goto('http://localhost:8123/game.html?stage=S001&mode=timeattack', { waitUntil: 'load' }); await p.waitForFunction(() => window.__game && __game.ready, null, { timeout: 60000 }).catch(() => {}); await p.waitForTimeout(1500);
  const r = await p.evaluate(() => {
    paused = true; restart(); paused = true; const out = [], ang = (A, B) => { let t = 0; for (let i = 0; i < 9; i++) t += A[i] * B[i]; return Math.acos(Math.max(-1, Math.min(1, (t - 1) / 2))) * 180 / Math.PI; }; let last = null, end = 0;
    for (let f = 0; f < 90; f++) { prevPos = S.pos.slice(); prevYaw = S.yaw; camMark(); KSim.step(S, { L: 1, R: 1 }); camStep(); for (let k = 1; k <= 4; k++) { draw(k / 4); if (last && f > 40) out.push(ang(ballR, last)); last = Array.from(ballR); } end = Math.max(end, ang(ballR, S.R)); }
    return { out, end };
  });
  await b.close(); const mx = Math.max(...r.out), mn = Math.min(...r.out); console.log('turn between two pictures: ' + mn.toFixed(2) + ' to ' + mx.toFixed(2) + ' degrees, off the simulation at the end of a step: ' + r.end.toFixed(5), errs);
  assert(!errs.length && mx < 7 && r.end < 0.01, 'the ball spins in steps'); console.log('ok');
})().catch(e => { console.error(e.message); process.exit(1); });
