// The native renderer against the web game, same inputs, same frame: node tests/native_shot.js [stage,stage] [frames] [outdir]. Needs the web server on :8123, gcc, and libegl-dev libgles-dev.
const { chromium } = require('playwright'), fs = require('fs'), os = require('os'), path = require('path'), cp = require('child_process'), root = path.join(__dirname, '..');
const stages = (process.argv[2] || 'S001,S004,S008,S012,S015,S020').split(','), N = +process.argv[3] || 240, dir = process.argv[4] || fs.mkdtempSync(path.join(os.tmpdir(), 'nshot')), W = 960, H = 640, SRC = process.env.PACK || root;
(async () => {
  const b0 = cp.spawnSync('sh', [path.join(root, 'native/build.sh'), dir], { encoding: 'utf8' }); if (b0.status) { console.log(b0.stderr); process.exit(1); }
  const b = await chromium.launch(), c = await b.newContext({ viewport: { width: W, height: H } }); let bad = 0;
  for (const st of stages) {
    const p = await c.newPage(); await p.addInitScript(() => { localStorage.setItem('kam_opt', JSON.stringify({ settle: 1, ballflat: 1, gatepass: 0, far: 0, climb: 0, refill: 0, wide: 0 })); }); await p.goto('http://localhost:8123/game.html?stage=' + st + '&mode=timeattack', { waitUntil: 'load' }); await p.waitForFunction(() => window.__kg && __kg.ready, null, { timeout: 60000 });
    const inp = Array.from({ length: N }, (_, i) => [1, i % 90 < 45 ? 0.25 : -0.2, i % 120 > 90 ? 1 : 0, i === N - 6 && N % 2 ? 1 : 0]);
    const r = await p.evaluate(inp => {
      paused = true; talk = false; if (window.kin && kin) kinClose(); restart(); talk = false; paused = true; const Sx = S; ouji = { pat: 0, t: 0 };
      for (const [f, t, d, u] of inp) { prevPos = S.pos.slice(); prevYaw = S.yaw; const q = KSim.tank(f, t), i = { fwd: f, turn: t, dash: !!d, flip: !!u }; KSim.step(S, i); camStep(); if (S.events.some(e => e.type === 'recover')) { prevPos = S.pos.slice(); prevYaw = S.yaw; cam.ready = false; } if (Math.abs(q.L) > 0.2 || Math.abs(q.R) > 0.2) { ouji.t += S.dash ? 2 : 1; if (ouji.t >= 4) { ouji.t = 0; ouji.pat = (ouji.pat + 1) % 4; } } else if (ouji.t === 0) ouji.pat = 0; }
      pulse = 0; draw(1); const px = new Uint8Array(canvas.width * canvas.height * 4); gl.readPixels(0, 0, canvas.width, canvas.height, gl.RGBA, gl.UNSIGNED_BYTE, px); let s = ''; for (let i = 0; i < px.length; i += 32768) s += String.fromCharCode.apply(null, px.subarray(i, i + 32768)); return { d: S.diam, n: S.attached.length, w: canvas.width, h: canvas.height, px: btoa(s) };
    }, inp);
    const q = cp.spawnSync(path.join(dir, 'shot'), [SRC, st, '1', String(W), String(H), path.join(dir, st + '.native'), '1'], { input: inp.map(x => x.join(' ')).join('\n') + '\n', encoding: 'utf8' }); if (q.status !== 0) { console.log(st, 'native: ' + q.stderr + ' ' + q.signal); bad++; continue; }
    const web = Buffer.from(r.px, 'base64'), nat = fs.readFileSync(path.join(dir, st + '.native')), flip = Buffer.alloc(web.length); for (let y = 0; y < H; y++) web.copy(flip, y * W * 4, (H - 1 - y) * W * 4, (H - y) * W * 4); fs.writeFileSync(path.join(dir, st + '.web'), flip);
    let off = 0, sum = 0; for (let i = 0; i < flip.length; i += 4) { const e = Math.max(Math.abs(flip[i] - nat[i]), Math.abs(flip[i + 1] - nat[i + 1]), Math.abs(flip[i + 2] - nat[i + 2])); sum += e; if (e > 24) off++; }
    const same = q.stdout.includes('diam ' + r.d + ' ') || Math.abs(+/diam (\S+)/.exec(q.stdout)[1] - r.d) === 0, pc = off / (W * H) * 100, ok = same && +/attached (\d+)/.exec(q.stdout)[1] === r.n && pc < 1.5 && r.w === W; if (!ok) bad++;
    console.log((ok ? 'ok   ' : 'BAD  ') + st + ' ' + N + ' frames, ' + r.d.toFixed(2) + ' cm, ' + r.n + ' on the ball, state ' + (same ? 'same' : 'DIFFERENT') + ', pixels that differ clearly: ' + pc.toFixed(2) + '%, mean difference ' + (sum / (W * H)).toFixed(2) + ' of 255'); await p.close();
  }
  await b.close(); console.log(dir); process.exit(bad ? 1 : 0);
})();
