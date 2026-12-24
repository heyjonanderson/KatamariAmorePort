// Compares native/sim/ksim.c with sim.js, bit for bit, every frame: node native/sim/check_sim.js [frames] [stage,stage] [set]
// sim.js drives (toward objects, random sticks, dashes, U-turns, walls), C replays the same inputs. Prints the first frame that differs.
const fs = require('fs'), path = require('path'), os = require('os'), cp = require('child_process'), root = path.join(__dirname, '../..'), K = require(path.join(root, 'sim.js'));
const N = +process.argv[2] || 3000, stages = process.argv[3] && process.argv[3] !== 'all' ? process.argv[3].split(',') : Array.from({ length: 21 }, (_, i) => 'S' + String(i + 1).padStart(3, '0')), sets = (process.argv[4] || 'TS').split('');
const bin = path.join(fs.mkdtempSync(path.join(os.tmpdir(), 'ksim')), 'simrun'), g = cp.spawnSync('gcc', ['-O2', '-std=c99', '-ffp-contract=off', '-o', bin, 'simrun.c', 'ksim.c', '-lm'], { cwd: __dirname, encoding: 'utf8' }); if (g.status) { console.log(g.stderr); process.exit(1); }
const NAMES = ['x', 'y', 'z', ...Array.from({ length: 9 }, (_, i) => 'R' + i), 'vx', 'vz', 'vy', 'dy', 'yaw', 'diam', 'volume', 'attached', 'picked', 'grounded', 'climb', 'lump', 'crumbled', 'layer', 'won', 'dashT', 'ripples', 'hits', 'events', 'objects', 'camrow', 'camnext', 'ray', 'floor'];
const dv = new DataView(new ArrayBuffer(8)), P = 0x100000001b3n, M = (1n << 64n) - 1n, ST = { map: 0, hidden: 1, fly: 2, ball: 3, buried: 4, gone: 5 };
const u32 = new Uint32Array(4);   // FNV-1a 64 on doubles without BigInt (16 bit limbs)
const hash = () => { let a = 0x2325, b = 0x8422, c = 0x9ce4, d = 0xcbf2; return { add(v) { dv.setFloat64(0, v === 0 ? 0 : v, true); for (let i = 0; i < 8; i++) { a ^= dv.getUint8(i); const t0 = a * 0x1b3, t1 = b * 0x1b3 + (t0 >>> 16), t2 = c * 0x1b3 + a * 0x100 + Math.floor(t1 / 65536), t3 = d * 0x1b3 + b * 0x100 + Math.floor(t2 / 65536); a = t0 & 65535; b = t1 & 65535; c = t2 & 65535; d = t3 & 65535; } }, val: () => c * 4294967296 + b * 65536 + a }; };
let bad = 0, total = 0, cur = -1; const extra = S => { if (S.frame === 1) cur = K.cameraRow(S); cur = K.cameraNext(S, cur); const o = [S.pos[0], S.pos[1] + S.diam, S.pos[2]], t = S.frame % 10 ? null : K.rayHit(S, ...o, -S.R[0], 0.25, -S.R[2], S.diam * 40, S.frame % 20 === 0), y = S.frame % 10 ? null : K.hitFloorAt(S, o[0], o[2], o[1]); return [K.cameraRow(S), cur, t === null ? -1 : t, y === null ? -1 : y]; };
for (const st of stages) for (const set of sets) {
  const file = path.join(root, 'data', st, 'play.json'), play = JSON.parse(fs.readFileSync(file, 'utf8')), base = play.mis.mission_floats[8];
  let seed = (parseInt(st.slice(1)) * 7919 + set.charCodeAt(0) * 104729) >>> 0; const rnd = () => (seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0) / 4294967296;
  [1, 2.5].forEach((mul, run) => {
    const start = run ? base * mul : 0, noT = set !== 'S', sw = run ? Math.floor(rnd() * 256) & ~2 : 0, S = K.create(play, Object.assign({ set, noTarget: noT }, start ? { startDiam: start } : {})); if (sw & 1) S.gatePass = true; if (sw & 128) S.soft = true; if (sw & 2) S.dashInf = true; if (sw & 4) S.climbLock = true; if (sw & 8) S.noCrumble = true; if (sw & 16) S.dashRefill = true; if (sw & 32) S.convMul = 4; if (sw & 64) S.climbFast = true;
    const lines = [], want = []; let mode = 0, left = 0, cur = null, tgt = null, crumbled = 0, climbs = 0, lumps = 0;
    for (let f = 0; f < N; f++) {
      if (f < 60) cur = [1, 0, 0, 0, 0, -1, 0, 0, -1];
      else {
        if (left-- <= 0) { mode = Math.floor(rnd() * 8); left = 10 + Math.floor(rnd() * 70); tgt = null; const r = () => rnd() * 2 - 1; cur = mode === 4 ? [2, r(), r(), 0, 0, -1, 0, 0, -1] : mode === 5 ? [3, r(), r(), r(), r(), -1, rnd() < 0.3 ? 1 : 0, 0, -1] : mode === 6 ? [4, r(), r(), 0, 0, -1, 0, 0, -1] : mode === 7 ? [0, 1, 1, 0, 0, -1, 1, 0, 1] : [1, 1, 0, 0, 0, -1, rnd() < 0.25 ? 1 : 0, 0, -1]; if (mode === 7) left += 40; }
        if (mode < 4) { if (!tgt || tgt.state !== 'map') { let b = 1e18; tgt = null; for (const o of S.objs) if (o.state === 'map' && o.catchMm <= S.diam * 10) { const d = Math.hypot(o.pos[0] - S.pos[0], (o.pos[1] - S.pos[1]) * 2, o.pos[2] - S.pos[2]); if (d < b) { b = d; tgt = o; } } }
          if (tgt) { let e = Math.atan2(tgt.pos[0] - S.pos[0], tgt.pos[2] - S.pos[2]) - S.yaw; e = Math.atan2(Math.sin(e), Math.cos(e)); cur[1] = Math.abs(e) > 1.2 ? 0 : 1; cur[2] = Math.max(-1, Math.min(1, -e * 2)); } }
        cur[7] = rnd() < 0.004 ? 1 : 0;
      }
      const [m, a, b, c, d, tap, dash, flip, Pw] = cur, inp = m === 1 ? { fwd: a, turn: b } : m === 2 ? { L: 0, R: 0, sx: a, sz: b } : m === 3 ? { L: 0, R: 0, sticks: [[a, b], [c, d]] } : m === 4 ? { L: 0, R: 0, pad: [a, b] } : { L: a, R: b, P: Pw >= 0 ? Pw : undefined }; if (dash) inp.dash = true; if (flip) inp.flip = true;
      lines.push(cur.join(' ')); K.step(S, inp);
      const h = hash(); for (const o of S.objs) { h.add(ST[o.state]); o.pos.forEach(h.add); if (o.state === 'ball') o.lpos.forEach(h.add); if (o.state === 'fly' || o.state === 'map') o.rot.forEach(h.add); }
      const c2 = S.lastRay.c; want.push([...S.pos, ...S.R, S.v[0], S.v[1], S.vy, S.dy, S.yaw, S.diam, S.volume, S.attached.length, S.picked, S.grounded ? 1 : 0, S.cw.on ? 1 : 0, S.ib.st, S.crumbled, S.layer, S.won ? 1 : 0, S.dashT, S.ripples.length, c2.ground.length * 100 + c2.wall.length, S.events.length, h.val(), ...extra(S)]); if (S.cw.on) climbs++; if (S.ib.st) lumps++;
    }
    const q = cp.spawnSync(bin, [file, set, String(start), noT ? '1' : '0', String(sw)], { input: lines.join('\n') + '\n', maxBuffer: 1 << 28 }), out = q.stdout, F = new Float64Array(out.buffer.slice(out.byteOffset, out.byteOffset + out.length)); let at = -1, diff = [];
    for (let f = 0; f < N && at < 0; f++) { diff = NAMES.map((n, i) => [n, F[f * 36 + i], want[f][i]]).filter(x => x[1] !== x[2]); if (diff.length) at = f; }
    total++; console.log((at < 0 ? 'ok   ' : 'DIFF ') + st + ' ' + set + ' start ' + (start || base) + ' cm, switches ' + sw + ': ' + N + ' frames, ' + S.picked + ' picked, ' + S.diam.toFixed(1) + ' cm, ' + S.crumbled + ' shaken off, ' + climbs + ' climbing, ' + lumps + ' on a lump' + (at < 0 ? '' : ' | frame ' + at + (q.status ? ' exit ' + q.status + ' ' + q.signal : '') + ' ' + diff.slice(0, 5).map(x => x[0] + ' ' + x[1] + ' / ' + x[2]).join(', '))); if (at >= 0) bad++;
  });
}
console.log(total + ' runs, ' + bad + ' differ'); process.exit(bad ? 1 : 0);
