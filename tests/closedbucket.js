// Roadmap "Human tester: no" items, checked by test: R2-17 stage end freezes play and timer (A180), R2-18 biggest size record floored to the mm (A180), R2-19 larger cutout works alone (A180).
// Needs playwright and a server on :8123 (python3 -m http.server 8123 in the repo).
const { chromium } = require('playwright'); let bad = 0; const chk = (c, m) => { console.log(c ? 'ok  ' : 'FAIL', m); if (!c) bad++; };
const ARGS = ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'];
async function open(b, q) { const p = await b.newPage({ viewport: { width: 900, height: 600 } }); p.errs = []; p.on('pageerror', e => p.errs.push(e.message)); await p.goto('http://localhost:' + (process.env.PORT || 8123) + '/game.html?' + q); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 }); return p; }
(async () => {
  const b = await chromium.launch({ args: ARGS });
  // R2-17: time runs out (time attack wins, story loses): frame counter and ball stop at once, even with a key held
  for (const mode of ['timeattack', 'story']) {
    const p = await open(b, 'stage=S001&mode=' + mode);
    await p.evaluate(() => { S.timeLimit = S.frame / 30 + 0.4; keys['ArrowUp'] = true; keys['KeyW'] = true; });
    await p.waitForFunction(() => S.won || lost, null, { timeout: 20000 }); await p.waitForTimeout(300);
    const a = await p.evaluate(() => ({ f: S.frame, pos: S.pos.slice(), tf: tFrame() })); await p.waitForTimeout(1500);
    const c = await p.evaluate(() => ({ f: S.frame, pos: S.pos.slice(), tf: tFrame() }));
    chk(c.f === a.f && c.tf === a.tf && c.pos.every((v, i) => v === a.pos[i]) && !p.errs.length, 'R2-17 ' + mode + ': frame ' + a.f + ' and the ball stay put 1.5 s after time is up');
    await p.close();
  }
  { const p = await open(b, 'stage=S001&mode=timeattack'); const a = await p.evaluate(() => { keys['ArrowUp'] = true; keys['KeyW'] = true; return S.pos.slice(); }); await p.waitForTimeout(1500); const c = await p.evaluate(() => S.pos.slice()); chk(Math.hypot(c[0] - a[0], c[2] - a[2]) > 5, 'control: the held key does move the ball while the run is on'); await p.close(); }
  // R2-17 goal cleared: S.won set by hand, same freeze
  { const p = await open(b, 'stage=S001&mode=timeattack'); await p.evaluate(() => { S.won = true; keys['ArrowUp'] = true; }); await p.waitForTimeout(400); const a = await p.evaluate(() => [S.frame, S.pos.slice()]); await p.waitForTimeout(1500); const c = await p.evaluate(() => [S.frame, S.pos.slice()]); chk(c[0] === a[0] && c[1].every((v, i) => v === a[1][i]), 'R2-17 goal cleared: frame ' + a[0] + ' and the ball stay put'); await p.close(); }
  // R2-18: record floored to the mm. 248.6 cm must save as 248.6, 248.69 as 248.6, 248.7 as 248.7 (Biggest ball, eternal)
  { const p = await open(b, 'stage=S001&mode=eternal'); const out = [];
    for (const d of [248.6, 248.69, 248.7, 248.60000000000002, 100.3]) { await p.evaluate(() => localStorage.removeItem('kam_rec')); out.push(await p.evaluate(dd => { S.diam = dd; saveRecord(); return JSON.parse(localStorage.getItem('kam_rec'))[STAGE][MODE]; }, d)); }
    console.log('records', out.join(' ')); chk(out.join() === '248.6,248.6,248.7,248.6,100.3', 'R2-18 biggest size is floored to the mm, 2m48cm6mm stays 6mm'); await p.close(); }
  // R2-34: an old record saved by a build that rounded up (248.7 for a run of 248.65) must not hide a new floored 248.6. A stamped record is never lowered, and a worse run changes nothing
  { const p = await open(b, 'stage=S001&mode=timeattack'); const run = (seed, d) => p.evaluate(([sd, dd]) => { localStorage.setItem('kam_rec', JSON.stringify({ S001: sd })); S.diam = dd; saveRecord(); return JSON.parse(localStorage.getItem('kam_rec')).S001; }, [seed, d]);
    const a = await run({ timeattack: 248.7 }, 248.62), c = await run({ timeattack: 248.7 }, 248.3), e = await run({ timeattack: 248.7, fl_timeattack: 1 }, 248.62), f = await run({}, 248.62), g = await run({ timeattack: 248.7, fl_timeattack: 1 }, 249.05);
    console.log('R2-34', JSON.stringify([a, c, e, f, g])); chk(a.timeattack === 248.6 && c.timeattack === 248.7 && e.timeattack === 248.7 && f.timeattack === 248.6 && g.timeattack === 249, 'R2-34 old rounded record is healed by a matching run, a worse run or a stamped record is kept, a bigger run wins'); await p.close(); }
  // R2-19: the larger cutout alone (OPT.cutbig) draws the cutout; with neither option it does not
  { const p = await open(b, 'stage=S001&mode=timeattack');
    const r = await p.evaluate(async () => { const o = gl.uniform4f, seen = {}; let cur = null; gl.uniform4f = function (loc, ...a) { if (loc === L.cut && (!cur || a[2] > cur[2])) cur = a; return o.call(this, loc, ...a); }; const get = async (c, big) => { OPT.cutout = c; OPT.cutbig = big; cur = null; await new Promise(res => setTimeout(res, 400)); return cur && cur.slice(); }; seen.none = await get(false, false); seen.cut = await get(true, false); seen.big = await get(false, true); seen.both = await get(true, true); return seen; });
    console.log('cut uniform', JSON.stringify(r)); chk(r.none && r.none[2] === 0 && r.cut && r.cut[2] > 0 && r.big && r.big[2] > 0 && r.both[2] >= r.cut[2], 'R2-19 larger cutout alone sets the cutout; none sets nothing'); chk(!p.errs.length, 'no page errors'); await p.close(); }
  await b.close(); process.exit(bad ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
