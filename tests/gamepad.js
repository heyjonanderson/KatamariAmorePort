// Gamepad (A200): a fake Xbox pad drives the ball, hides the touch buttons, pauses, and walks the pause menu
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }); let bad = 0; const ok = (n, c, x) => { console.log((c ? 'ok   ' : 'FAIL ') + n + (x ? ' ' + JSON.stringify(x) : '')); if (!c) bad++; };
  const p = await b.newPage({ viewport: { width: 700, height: 460 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.addInitScript(() => { window.__gp = { axes: [0, 0, 0, 0], buttons: Array.from({ length: 17 }, () => ({ pressed: false, value: 0 })), connected: true, id: 'fake', mapping: 'standard' }; navigator.getGamepads = () => [window.__gp]; });
  await p.goto('http://localhost:8123/game.html?stage=S001&mode=timeattack&nodemo=1'); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 });
  ok('on screen buttons shown before use', await p.evaluate(() => getComputedStyle($('bTurn')).display !== 'none'));
  await p.evaluate(() => { __gp.axes[1] = -1; __gp.axes[3] = -1; }); await p.waitForTimeout(1500);
  const r = await p.evaluate(() => ({ spd: S.speed, noscreen: document.body.classList.contains('noscreen'), turnHidden: getComputedStyle($('bTurn')).display === 'none', dashHidden: getComputedStyle($('bDash')).display === 'none' }));
  ok('both sticks up rolls forward', r.spd > 0.1, r); ok('touch buttons hidden', r.noscreen && r.turnHidden && r.dashHidden);
  await p.evaluate(() => { __gp.axes[1] = -1; __gp.axes[3] = 1; }); await p.waitForTimeout(800); const yaw0 = await p.evaluate(() => S.yaw); await p.waitForTimeout(600); const yaw1 = await p.evaluate(() => S.yaw);
  ok('opposite sticks spin', Math.abs(yaw1 - yaw0) > 0.05, { yaw0, yaw1 });
  await p.evaluate(() => { __gp.axes[1] = 0; __gp.axes[3] = 0; __gp.buttons[9] = { pressed: true, value: 1 }; }); await p.waitForTimeout(200); await p.evaluate(() => { __gp.buttons[9] = { pressed: false, value: 0 }; }); await p.waitForTimeout(200);
  ok('Start pauses', await p.evaluate(() => paused === true));
  await p.evaluate(() => { __gp.buttons[13] = { pressed: true, value: 1 }; }); await p.waitForTimeout(150); await p.evaluate(() => { __gp.buttons[13] = { pressed: false, value: 0 }; }); await p.waitForTimeout(200);
  ok('D-pad focuses a pause button', await p.evaluate(() => !!document.querySelector('#pause .padfocus')), await p.evaluate(() => (document.querySelector('#pause .padfocus') || {}).id));
  await p.evaluate(() => { __gp.buttons[1] = { pressed: true, value: 1 }; }); await p.waitForTimeout(200); await p.evaluate(() => { __gp.buttons[1] = { pressed: false, value: 0 }; }); await p.waitForTimeout(200);
  ok('B resumes', await p.evaluate(() => paused === false));
  // keyboard takes the screen back, touch brings the buttons back
  await p.keyboard.down('KeyW'); await p.waitForTimeout(100); await p.keyboard.up('KeyW');
  ok('keyboard input after the pad hands control back', await p.evaluate(() => lastKb > KPad.state.used));
  ok('no page errors', errs.length === 0, errs.slice(0, 2)); await b.close(); process.exit(bad ? 1 : 0);
})();
