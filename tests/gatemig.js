// The gateway switch (A232) reaches saved settings once: on for Amore, Easy and own mixes, off for Classic, and a later choice is kept
const { chromium } = require('playwright');
(async () => { const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader'] }); let bad = 0;
  for (const [n, want] of [['none', true], ['amore', true], ['easy', true], ['classic', false], ['mix', true], ['chosen', false]]) { const c = await b.newContext(), p = await c.newPage(); await p.goto('http://localhost:8123/import.html');
    if (n !== 'none') await p.evaluate(n => { const A = { perfect: 1, refill: 1, ballflat: 1, bkclock: 1, climb: 1, sizeroll: 1, pachud: 1, far: 1, combo3: 1, modetext: 1, pickleft: 1, royalwarp: 1, settle: 1 }, s = { amore: A, easy: { ...A, minute: 1, dashinf: 1, nocrumble: 1 }, classic: { far: 1, climb: 1, pachud: 1, ballflat: 1 }, mix: { ...A, quiet: 1 }, chosen: { ...A, gatepass: false } }[n]; const o = { mig1222: 1 }; for (const k in s) o[k] = !!s[k]; localStorage.setItem('kam_opt', JSON.stringify(o)); }, n);
    await p.goto('http://localhost:8123/game.html?stage=S013&mode=timeattack'); await p.waitForFunction(() => window.__kg && __kg.ready && S && S.frame > 1, null, { timeout: 90000 });
    const r = await p.evaluate(() => ({ sim: S.gatePass, preset: presetNow() })), ok = r.sim === want && (!['amore', 'easy', 'classic'].includes(n) || r.preset === n); if (!ok) bad = 1; console.log(ok ? 'ok  ' : 'FAIL', n, JSON.stringify(r)); await c.close(); }
  await b.close(); process.exit(bad); })();
