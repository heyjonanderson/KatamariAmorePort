// A186: "Stop with this size" (Exact Size) and "Stop rolling" (Eternal) come back after Retry. Needs playwright and a server on :8123 (python3 -m http.server 8123 in the repo).
const { chromium } = require('playwright');
async function run(mode) {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 900, height: 600 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.goto('http://localhost:8123/game.html?stage=S001&mode=' + mode); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 });
  const d = () => p.evaluate(() => document.getElementById('bStop').style.display);
  const before = await d();
  await p.evaluate(() => { S.won = true; }); await p.waitForFunction(() => resShown === true, null, { timeout: 20000 });
  const during = await d();
  await p.evaluate(() => document.getElementById('rRetry').onclick()); await p.waitForFunction(() => resShown === false && S.frame < 60, null, { timeout: 20000 });
  const after = await d(); await b.close(); return { before, during, after, errs };
}
(async () => {
  let ok = true;
  for (const m of ['exact', 'eternal']) { const r = await run(m); console.log(m, JSON.stringify(r)); if (!(r.before === 'block' && r.during === 'none' && r.after === 'block' && !r.errs.length)) ok = false; }
  const s = await run('story'); console.log('story', JSON.stringify(s)); if (!(s.before === 'none' && s.after === 'none')) ok = false;
  console.log(ok ? 'ok' : 'FAIL'); process.exit(ok ? 0 : 1);
})();
