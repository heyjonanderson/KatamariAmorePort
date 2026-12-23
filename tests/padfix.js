// Tester 2026-12-22: diagonal two-stick slide, on screen buttons clicked with a mouse while a gamepad is connected, HUD canvas after a height-only resize
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }); let bad = 0; const ok = (n, c, x) => { console.log((c ? 'ok   ' : 'FAIL ') + n + (x !== undefined ? ' ' + JSON.stringify(x) : '')); if (!c) bad++; };
  const errs = [];
  async function open() {
    const p = await b.newPage({ viewport: { width: 700, height: 460 } }); p.on('pageerror', e => errs.push(e.message));
    await p.addInitScript(() => { window.__gp = { axes: [0, 0, 0, 0], buttons: Array.from({ length: 17 }, () => ({ pressed: false, value: 0 })), connected: true, id: 'fake', mapping: 'standard' }; navigator.getGamepads = () => [window.__gp]; });
    await p.goto('http://localhost:8123/game.html?stage=S001&mode=timeattack&nodemo=1'); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 }); return p;
  }
  async function move(axes) {
    const p = await open(); await p.waitForTimeout(300);
    const a = await p.evaluate(() => ({ p: S.pos.slice(), y: S.yaw })); await p.evaluate(ax => { __gp.axes = ax.slice(); }, axes); await p.waitForTimeout(500);
    const c = await p.evaluate(() => ({ p: S.pos.slice(), inp: readInput() })); await p.close();
    // movement in the ball's starting frame: f forward, r right
    const dx = c.p[0] - a.p[0], dz = c.p[2] - a.p[2];
    return { d: [dx, dz], sticks: !!c.inp.sticks };
  }
  const n = v => { const l = Math.hypot(v[0], v[1]) || 1; return [v[0] / l, v[1] / l]; }, dot = (u, v) => { const a = n(u), c = n(v); return a[0] * c[0] + a[1] * c[1]; };
  const F = await move([0, -1, 0, -1]), R = await move([1, 0, 1, 0]), UR = await move([0.65, -0.76, 0.65, -0.76]), UL = await move([-0.65, -0.76, -0.65, -0.76]);
  ok('up-right uses both stick vectors', UR.sticks && UL.sticks);
  ok('up-right goes forward and right', dot(UR.d, F.d) > 0.2 && dot(UR.d, R.d) > 0.2, { f: dot(UR.d, F.d), r: dot(UR.d, R.d) });
  ok('up-left goes forward and left', dot(UL.d, F.d) > 0.2 && dot(UL.d, R.d) < -0.2, { f: dot(UL.d, F.d), r: dot(UL.d, R.d) });
  const p = await open();
  await p.evaluate(() => { OPT.keeptouch = 1; applyOptSim(); __gp.axes[1] = -1; __gp.axes[3] = -1; }); await p.waitForTimeout(500);
  await p.evaluate(() => { __gp.axes = [0, 0, 0, 0]; }); await p.waitForTimeout(200);
  const bt = await p.locator('#bTurn').boundingBox(); ok('U-turn button stays shown', !!bt);
  if (bt) { await p.mouse.move(bt.x + bt.width / 2, bt.y + bt.height / 2); await p.mouse.down(); await p.waitForTimeout(150); ok('mouse on U-turn turns the ball', await p.evaluate(() => readInput().flip === true && (S.flipT > 0 || S.flipHeld))); await p.mouse.up(); }
  for (const h of [700, 380]) {
    await p.setViewportSize({ width: 700, height: h }); await p.waitForTimeout(500);
    const z = await p.evaluate(() => { const c = $('hud'), d = Math.min(devicePixelRatio || 1, 2); return [c.height, Math.floor(c.clientHeight * d)]; });
    ok('HUD canvas follows height ' + h, z[0] === z[1], z);
  }
  ok('no page errors', !errs.length, errs); await b.close(); process.exit(bad ? 1 : 0);
})();
