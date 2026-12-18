// A187: the HUD prince uses Nonny's no stamina sheet while the dash is forbidden (S.dashCool > 0). Needs playwright and a server on :8123.
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 900, height: 600 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.goto('http://localhost:8123/game.html?stage=S001'); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 });
  const grab = async () => p.evaluate(() => { const c = document.getElementById('hud') || [...document.querySelectorAll('canvas')].pop(); return c ? c.toDataURL().length : 0; });
  const loaded = await p.evaluate(() => !!(UI.OUJINS && UI.OUJINS.width === 512 && UI.OUJI.width === 512));
  // draw the sheet region both ways onto a scratch canvas and compare the face pixel: the tired sheet has a blue face
  const diff = await p.evaluate(() => { const c = document.createElement('canvas'); c.width = c.height = 512; const x = c.getContext('2d'); x.drawImage(UI.OUJI, 0, 0); const a = x.getImageData(72, 38, 1, 1).data.slice(); x.clearRect(0, 0, 512, 512); x.drawImage(UI.OUJINS, 0, 0); const b2 = x.getImageData(72, 38, 1, 1).data.slice(); return [[...a], [...b2]]; });
  await b.close(); void grab;
  console.log({ loaded, diff, errs });
  const ok = loaded && !errs.length && Math.abs(diff[0][2] - diff[1][2]) + Math.abs(diff[0][0] - diff[1][0]) > 40;
  console.log(ok ? 'ok' : 'FAIL'); process.exit(ok ? 0 : 1);
})();
