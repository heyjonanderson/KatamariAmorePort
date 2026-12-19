// A208: the camera eye floor is the ground under the ball, not world y = 0. Stages whose floor is below y = 0 (S008 Secret Lab, S013 Space Colony)
// had the eye clamped to y 0.1 and looked straight down. At the start the eye must sit about the row's 'up' above the ball, at both aspect ratios.
const { chromium } = require('playwright'); let bad = 0;
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  for (const st of ['S008', 'S013']) for (const [W, H] of [[962, 720], [1920, 1080]]) {
    const p = await b.newPage({ viewport: { width: W, height: H } });
    await p.goto('http://localhost:8123/game.html?stage=' + st + '&mode=timeattack&nodemo=1');
    await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame >= 0 && G.ready, null, { timeout: 90000 }).catch(() => {});
    await p.waitForTimeout(2000);
    const r = await p.evaluate(() => ({ dy: cam.eyeY - S.pos[1], up: cam.up, back: cam.back }));
    const ok = Math.abs(r.dy - r.up) < 0.25 * r.up + 2; if (!ok) bad++;
    console.log(st, W + 'x' + H, 'eye above ball', r.dy.toFixed(1), 'row up', r.up.toFixed(1), ok ? 'ok' : 'BAD'); await p.close();
  }
  await b.close(); console.log(bad ? 'FAIL' : 'PASS'); process.exit(bad ? 1 : 0);
})();
