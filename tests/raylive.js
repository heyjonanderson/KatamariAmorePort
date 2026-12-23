// What the browser build really runs with: ray mode, object rays, and the 18 fixed contact points
const { chromium } = require('playwright');
(async () => { const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }), p = await b.newPage();
  await p.goto('http://localhost:8123/game.html?stage=S015&mode=story&nodemo=1&unlock=all'); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 });
  const r = await p.evaluate(() => ({ ray: !!S.ray, rayObjs: !!S.rayObjs, climbKeep: S.climbKeep, climbLock: S.climbLock, pts: KSim.distortPoints ? KSim.distortPoints(S, S.diam / 2, S.pos, 0, false).length : 'n/a' })); console.log(JSON.stringify(r)); await b.close(); process.exit(r.ray && r.pts >= 19 ? 0 : 1); })();
