// P16 (A186): the dash speed lines are off by default (testers: the original has none); ?lines=1 brings them back. ?off=all removes the other dash effects ?off=all removes every dash effect candidate. Needs playwright and a server on :8123 (python3 -m http.server 8123 in the repo)
const { chromium } = require('playwright');
async function count(q) {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 900, height: 600 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.goto('http://localhost:8123/game.html?stage=S001&mode=story' + q); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 });
  await p.keyboard.down('ArrowUp'); await p.keyboard.down('Space'); await p.waitForTimeout(2500);
  const n = await p.evaluate(() => { const c = document.getElementById('hud'), x = c.getContext('2d'), W = c.width, H = c.height; let n = 0; for (const [x0, x1] of [[0, 0.2], [0.8, 1]]) { const d = x.getImageData(Math.floor(x0 * W), Math.floor(0.25 * H), Math.floor((x1 - x0) * W), Math.floor(0.5 * H)).data; for (let i = 3; i < d.length; i += 4) if (d[i] > 20) n++; } return [n, S.dash, +S.speed.toFixed(2)]; });
  await b.close(); return { n, errs };
}
(async () => {
  let ok = false;
  for (let tries = 0; tries < 2 && !ok; tries++) {   // one pass in about ten shows a full-screen HUD flash (sound prompt or fade) in the counted flanks, so a failure is run once more
    const a = await count('&lines=1'), o = await count(''), all = await count('&off=all');
    console.log('lines=1', JSON.stringify(a), 'default', JSON.stringify(o), 'off=all', JSON.stringify(all));
    ok = a.n[1] && a.n[0] - o.n[0] > 200 && Math.abs(o.n[0] - all.n[0]) < 150 && !a.errs.length && !o.errs.length && !all.errs.length;   // the lines add about 600 pixels on the flanks; the rest of the 2D layer there (portrait, gear) stays
  }
  console.log(ok ? 'ok' : 'FAIL'); process.exit(ok ? 0 : 1);
})();
