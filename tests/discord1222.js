// Fixes from the testers' Discord, 2026-12-22: time shown in whole seconds, Are you sure card, mode screen and Trial Level languages, no rough or untested labels, stick straight ahead, warp test button, Catch size button hidden, image retry
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }); let bad = 0; const ok = (n, c, x) => { console.log((c ? 'ok   ' : 'FAIL ') + n + (x !== undefined ? ' ' + JSON.stringify(x) : '')); if (!c) bad++; };
  const errs = [];
  async function open(url, gp) {
    const p = await b.newPage({ viewport: { width: 900, height: 600 } }); p.on('pageerror', e => errs.push(e.message));
    if (gp) await p.addInitScript(() => { window.__gp = { axes: [0, 0, 0, 0], buttons: Array.from({ length: 17 }, () => ({ pressed: false, value: 0 })), connected: true, id: 'fake', mapping: 'standard' }; navigator.getGamepads = () => [window.__gp]; });
    await p.goto('http://localhost:8123/' + url); return p;
  }
  const game = async (q, gp) => { const p = await open('game.html?nodemo=1&' + q, gp); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 }); return p; };
  let p = await game('stage=S001&mode=exact&testwarp=1');
  ok('time is whole seconds, counted down to', await p.evaluate(() => [KText.fmtTime(419.7), KText.fmtTime(216.9)].join(' | ')) .then(s => /6\D+59/.test(s) && /3\D+36/.test(s)));
  await p.click('#bStop'); ok('Are you sure card', await p.evaluate(() => $('sure').style.display === 'flex' && $('pause').style.display === 'none' && paused), await p.evaluate(() => $('sure').innerText));
  await p.click('#sureNo'); ok('No goes back to the game', await p.evaluate(() => $('sure').style.display === 'none' && !paused && !S.won));
  await p.click('#bStop'); await p.click('#sureYes'); ok('Yes ends the run', await p.evaluate(() => S.won === true && $('sure').style.display === 'none'));
  await p.close();
  p = await game('stage=S001&mode=story&testwarp=1'); const rec = await p.evaluate(() => !!S.recover); await p.click('#bWarp'); await p.waitForTimeout(400);
  ok('warp button starts the Royal Warp', rec && await p.evaluate(() => !!warp)); 
  { const q = await game('stage=S002&mode=story'); ok('no warp button by default', await q.evaluate(() => !$('bWarp'))); await q.evaluate(() => { OPT.royalwarp = 1; setPause(true); }); await q.click('#pOWarpBtn'); ok('switch label', /: on$/.test(await q.evaluate(() => $('pOWarpBtn').textContent))); await q.click('#pResume'); await q.click('#bWarp'); await q.waitForTimeout(400); ok('switch shows a button that warps', await q.evaluate(() => !!warp)); await q.reload(); await q.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 }); ok('button is still there after a reload', await q.evaluate(() => !!$('bWarp') && $('bWarp').style.display === 'block')); await q.close(); }
  await p.click('#bPause'); ok('Catch size button hidden', await p.evaluate(() => getComputedStyle($('pCatch')).display === 'none')); await p.close();
  const run = async axes => { const g = await game('stage=S001&mode=timeattack', true); await g.waitForTimeout(300); await g.evaluate(a => { __gp.axes = a.slice(); }, axes); await g.waitForTimeout(1500); const r = await g.evaluate(() => ({ spd: S.speed, P: readInput().P })); await g.close(); return r; };
  const full = await run([0, -1, 0, -1]), off = await run([0.3, -0.86, 0.26, -0.88]);
  ok('a slightly slanted push goes as fast as a straight one', off.spd > full.spd * 0.95, { full: full.spd, off: off.spd, P: off.P });
  for (const lang of ['en', 'fr', 'de', 'ja']) {
    p = await open('menu.html'); await p.evaluate(l => localStorage.setItem('kl_lang', l), lang); await p.reload(); await p.waitForFunction(() => typeof modeScreen === 'function' && window.KText && KText.group('SELECT_MODE').length, null, { timeout: 60000 });
    const r = await p.evaluate(() => { stageIdx = 0; pack = 1; modeScreen(); const bt = [...$('mBtns').children], last = bt[bt.length - 1]; last.onmouseenter(); const a = last.getBoundingClientRect(), c = $('mInfo').getBoundingClientRect(), s = $('sMode').getBoundingClientRect(); return { name: last.textContent, info: $('mInfo').textContent, clear: c.top >= a.bottom - 1, inside: c.bottom <= s.bottom + 1, lang: KText.lang }; });
    ok('Trial Level blurb under the button (' + lang + ')', r.clear && r.inside && r.lang === lang && (lang === 'en' || r.name !== 'Trial Level'), r); await p.close();
  }
  p = await open('menu.html'); await p.waitForFunction(() => typeof stageScreen === 'function' && window.KText && KText.group('PACK_STAGE').length, null, { timeout: 60000 });
  ok('no rough or untested labels', await p.evaluate(() => [1, 2, 3].every(k => { pack = k; stageScreen(); return !/rough|untested/i.test($('sStage').textContent); })));
  let n = 0; await p.route('**/ui/IMAGE/SYSIMG04.png*', r => (n++ ? r.continue() : r.abort()));
  ok('a failed image download is tried again', await p.evaluate(() => new Promise(res => { const s = document.createElement('script'); s.src = 'pack.js'; s.onload = () => KData.img('ui/IMAGE/SYSIMG04.png').then(i => res(i.width > 0), () => res(false)); if (window.KData) KData.img('ui/IMAGE/SYSIMG04.png').then(i => res(i.width > 0), () => res(false)); else document.head.appendChild(s); })), { tries: n });
  ok('no page errors', !errs.length, errs); await b.close(); process.exit(bad ? 1 : 0);
})();
