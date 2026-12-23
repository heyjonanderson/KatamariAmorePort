// R2-35: the HUD prince shows the idle frames when the ball is still, the walk frames while it moves (also coasting with no input), the running frames 8 to 10 in a dash and while braking (A253).
// Needs playwright and a server on :8123. Reads the frame index the portrait draw would pick by wrapping drawImage on the HUD canvas.
const { chromium } = require('playwright'); let bad = 0; const chk = (c, m) => { console.log(c ? 'ok  ' : 'FAIL', m); if (!c) bad++; };
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 900, height: 600 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
  await p.goto('http://localhost:8123/game.html?stage=S001&mode=timeattack'); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.frame > 5, null, { timeout: 60000 });
  const grab = () => p.evaluate(() => { const OX = [[24, 146, 268, 390], [20, 144, 267, 386], [22, 143, 265, 382]], OY = [12, 174, 335]; const o = hx.drawImage; let got = null; hx.drawImage = function (img, sx, sy, sw, sh, ...r) { if (sw === 96 && sh === 152) { for (let ro = 0; ro < 3; ro++) for (let c = 0; c < 4; c++) if (OX[ro][c] === sx && OY[ro] === sy) got = ro * 4 + c; } return o.apply(this, [img, sx, sy, sw, sh, ...r]); }; return new Promise(res => setTimeout(() => { hx.drawImage = o; res({ fr: got, speed: S.speed, dash: !!S.dash || ouji.hs === 2 }); }, 120)); });
  const idle = new Set(); for (let i = 0; i < 12; i++) { const g = await grab(); if (g.speed <= 0.05) idle.add(g.fr); await p.waitForTimeout(150); }
  console.log('idle frames seen', [...idle].join()); chk([...idle].every(f => [4, 5, 6].includes(f)) && idle.size >= 2, 'a still ball shows idle frames 4, 5, 6 and they change');
  await p.evaluate(() => { keys['ArrowUp'] = true; keys['KeyW'] = true; }); await p.waitForTimeout(900);
  const mv = new Set(); for (let i = 0; i < 12; i++) { const g = await grab(); if (g.speed > 0.05 && !g.dash) mv.add(g.fr); await p.waitForTimeout(90); }
  console.log('moving frames seen', [...mv].join()); chk([...mv].every(f => f >= 0 && f <= 3) && mv.size >= 2, 'a moving ball shows the walk frames 0 to 3');
  await p.evaluate(() => { keys['ArrowUp'] = false; keys['KeyW'] = false; S.v[0] = 40; S.v[2] = 40; }); await p.waitForTimeout(60);
  const co = new Set(); for (let i = 0; i < 6; i++) { const g = await grab(); if (g.speed > 0.05 && !g.dash) co.add(g.fr); }
  console.log('coasting frames seen', [...co].join()); chk(co.size === 0 || [...co].every(f => f >= 0 && f <= 3), 'a coasting ball with no input shows walk frames, not frame 0 or idle');
  const run = await p.evaluate(() => { const PIC = [[0, 1, 2, 3], [4, 5, 6, 5], [8, 9, 10, 9]], keep = S, go = o => { S = Object.assign({ speed: 1, flipT: 0, brake: false, wheelSpin: false, dash: false }, o.s); ouji = { pat: 1, t: 0, hs: 1, hf: 0, ht: 0 }; const out = [], pat = []; for (let i = 0; i < 9; i++) { princeAnim(!!o.i); out.push(PIC[ouji.hs][ouji.hf]); pat.push(ouji.pat); } return out.join() + ' ' + pat.join(''); };
    const r = { walk: go({ i: 1 }), coast: go({}), still: go({ s: { speed: 0 } }), turn: go({ i: 1, s: { speed: 0 } }), dash: go({ i: 1, s: { dash: true } }), brake: go({ i: 1, s: { brake: true } }), hop: go({ i: 1, s: { flipT: 5 } }) }; S = keep; return r; });
  console.log(run); chk(run.walk === '0,0,1,1,2,2,3,3,0 111222233' && run.coast === run.walk && run.turn === run.walk, 'walk: a picture every 2 frames in the corner, a pose every 4 at the ball, also coasting and turning on the spot');
  chk(run.still.endsWith(' 000000000') && run.hop.endsWith(' 000000000') && run.hop.startsWith('4,4,4,5,5,5,5,6'), 'standing still and in the quick turn: straight, idle pictures'); chk(run.dash.startsWith('8,9,10,9,8') && run.brake === '8,9,10,9,8,9,10,9,8 230123012', 'dash and brake: the running pictures, one a frame');
  chk(!errs.length, 'no page errors ' + errs.join(';')); await b.close(); process.exit(bad ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
