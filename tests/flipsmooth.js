// The camera during a quick turn, drawn at 120 pictures a second while the simulation runs at 30: the eye has to move a little in every picture, not in steps (Nonny 2026-12-22, A242)
const { chromium } = require('playwright'), assert = require('assert');
(async () => {
  const b = await chromium.launch(), p = await (await b.newContext({ viewport: { width: 960, height: 640 } })).newPage(); await p.goto('http://localhost:8123/game.html?stage=S001&mode=timeattack', { waitUntil: 'load' }); await p.waitForFunction(() => window.__kg && __kg.ready, null, { timeout: 60000 });
  const r = await p.evaluate(() => {
    paused = true; restart(); paused = true; const look0 = M.look, out = []; let eye = null; M.look = (e, t, u) => { eye = e.slice(); return look0(e, t, u); };
    for (let f = 0; f < 90; f++) { prevPos = S.pos.slice(); prevYaw = S.yaw; if (typeof camMark === 'function') camMark(); KSim.step(S, { fwd: 0, turn: 0, flip: f === 10 }); camStep(); for (let k = 0; k < 4; k++) { draw(k / 4); out.push(cam.e); } }
    M.look = look0; return out;
  });
  const still = [], steps = []; for (let i = 1; i < r.length; i++) { const d = Math.abs(r[i] - r[i - 1]) * 180 / Math.PI; steps.push(d); } const moving = steps.slice(40, 200), big = Math.max(...moving), zero = moving.filter((d, i) => d < 1e-9 && moving.slice(Math.max(0, i - 3), i).some(x => x > 0.05) && moving.slice(i + 1, i + 4).some(x => x > 0.05)).length;   // a still picture between moving ones is a stutter; the pause overhead is not
  console.log('largest camera step between two pictures', big.toFixed(2), 'degrees, pictures without movement in the middle of it', zero); await b.close(); assert(zero === 0 && big < 6, 'the camera moves in steps'); console.log('ok');
})().catch(e => { console.error(e.message); process.exit(1); });
