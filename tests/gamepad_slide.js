// Gamepad slide (A202): both sticks pushed left or right slide the ball sideways, perpendicular to a forward roll, and in opposite ways
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }); let bad = 0; const ok = (n, c, x) => { console.log((c ? 'ok   ' : 'FAIL ') + n + (x ? ' ' + JSON.stringify(x) : '')); if (!c) bad++; };
  async function run(axes) {
    const p = await b.newPage({ viewport: { width: 700, height: 460 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
    await p.addInitScript(() => { window.__gp = { axes: [0, 0, 0, 0], buttons: Array.from({ length: 17 }, () => ({ pressed: false, value: 0 })), connected: true, id: 'fake', mapping: 'standard' }; navigator.getGamepads = () => [window.__gp]; });
    await p.goto('http://localhost:8123/game.html?stage=S001&mode=timeattack&nodemo=1'); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 });
    await p.evaluate(() => { __gp.buttons[0] = { pressed: false, value: 0 }; __gp.axes[1] = -0.01; }); await p.waitForTimeout(300);
    const a = await p.evaluate(() => ({ p: S.pos.slice(), y: S.yaw })); await p.evaluate(ax => { __gp.axes = ax.slice(); }, axes); await p.waitForTimeout(1200);
    const c = await p.evaluate(() => ({ p: S.pos.slice(), y: S.yaw })); await p.close();
    return { d: [c.p[0] - a.p[0], c.p[2] - a.p[2]], dy: c.y - a.y, errs };
  }
  const n = v => { const l = Math.hypot(v[0], v[1]) || 1; return [v[0] / l, v[1] / l]; };
  const F = await run([0, -1, 0, -1]), L = await run([-1, 0, -1, 0]), R = await run([1, 0, 1, 0]), M = await run([-0.3, -1, -0.3, -1]);
  const dot = (u, v) => { const a = n(u), c = n(v); return a[0] * c[0] + a[1] * c[1]; };
  ok('forward moves', Math.hypot(...F.d) > 2, F.d);
  ok('both left moves the ball', Math.hypot(...L.d) > 1, L.d); ok('both right moves the ball', Math.hypot(...R.d) > 1, R.d);
  ok('slide is sideways to a forward roll', Math.abs(dot(L.d, F.d)) < 0.5 && Math.abs(dot(R.d, F.d)) < 0.5, { l: dot(L.d, F.d), r: dot(R.d, F.d) });
  ok('left and right slide opposite ways', dot(L.d, R.d) < -0.5, dot(L.d, R.d));
  ok('slide does not spin the ball much', Math.abs(L.dy) < 0.3 && Math.abs(R.dy) < 0.3, { l: L.dy, r: R.dy });
  ok('both up with a little x stays a forward roll', dot(M.d, F.d) > 0.8, dot(M.d, F.d));
  ok('no page errors', !(F.errs.length + L.errs.length + R.errs.length + M.errs.length)); await b.close(); process.exit(bad ? 1 : 0);
})();
