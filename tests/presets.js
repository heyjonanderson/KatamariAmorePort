// A195: first visit gets the Amore set, the three difficulty presets and the two resets set the switches, Easy reaches the sim (unlimited dash, no crumble), the Perfect option counts 1 percent of the goal.
// Needs playwright and a server on :8123.
const { chromium } = require('playwright'); let bad = 0; const chk = (c, m) => { console.log(c ? 'ok  ' : 'FAIL', m); if (!c) bad++; };
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 900, height: 600 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  const open = async q => { await p.goto('http://localhost:8123/game.html?' + q); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 }); };
  await open('stage=S001&mode=timeattack'); await p.evaluate(() => { localStorage.clear(); }); await open('stage=S001&mode=timeattack');
  const first = await p.evaluate(() => ({ cur: presetNow(), perfect: !!OPT.perfect, refill: !!OPT.refill, climb: !!OPT.climb, minute: !!OPT.minute, inf: !!S.dashInf }));
  chk(first.cur === 'amore' && first.perfect && first.refill && first.climb && !first.minute && !first.inf, 'first visit starts on the Amore set ' + JSON.stringify(first));
  await p.evaluate(() => { setPause(true); PM.page('Rolling'); });
  await p.click('#pPEasy'); const easy = await p.evaluate(() => ({ cur: presetNow(), minute: !!OPT.minute, inf: !!S.dashInf, nc: !!S.noCrumble, txt: document.getElementById('pPEasy').getAttribute('aria-pressed') }));
  chk(easy.cur === 'easy' && easy.minute && easy.inf && easy.nc && easy.txt === 'true', 'Easy: extra minute, unlimited dash and no crumble reach the sim ' + JSON.stringify(easy));
  const dash = await p.evaluate(() => { S.dashInf = true; const ds = S.dS; ds.dur = 0; ds.forbid = true; KSim.step(S, { L: 0, R: 0 }); return [ds.dur, ds.forbid, KSim.DASH ? KSim.DASH.maxDur : null]; });
  console.log('dash after a step with the meter empty', JSON.stringify(dash)); chk(dash[1] === false && dash[0] > 0, 'unlimited dash refills an empty meter');
  await p.click('#pPClassic'); const og = await p.evaluate(() => ({ cur: presetNow(), any: PKEYS.filter(k => OPT[k]), light: SET.light, inf: !!S.dashInf }));
  chk(og.cur === 'classic' && og.any.slice().sort().join() === 'ballflat,climb,far,pachud' && og.light === 0 && !og.inf, 'Classic: straight climb, long draw and show dots on (testers 12/18), the ball core unlit as in the original (A225), original lighting ' + JSON.stringify(og));
  await p.click('#pPAmore'); const rec = await p.evaluate(() => ({ cur: presetNow(), climb: !!OPT.climb }));
  chk(rec.cur === 'amore' && rec.climb, 'Amore again');
  await p.click('#pO_climb'); const cus = await p.evaluate(() => presetNow()); chk(cus === null, 'one switch changed: no preset is marked');
  const pm = await p.evaluate(async () => { const r = {}; for (const st of ['S001', 'S002', 'S006', 'S015']) { const pl = await (await fetch('data/' + st + '/play.json')).json(); const old = play; play = pl; r[st] = perfMm(); play = old; } return r; });
  console.log('perfect threshold in mm', JSON.stringify(pm)); chk(pm.S001 === 10 && pm.S002 === 20 && pm.S006 === 4000 && pm.S015 === 10, 'Perfect counts 1 percent of the goal, 1 cm at least');
  await p.evaluate(() => { setPause(false); });
  chk(!errs.length, 'no page errors ' + errs.join(';')); await b.close(); process.exit(bad ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
