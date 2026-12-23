// Roll at a map box (default: the Kids' Room chests, tester 2026-12-19) at several ball sizes, with and without lumps. Reports climbed on top / how deep the centre got
// node tests/chest.js [stage] [x] [z] [yawDeg] [topY] ; the ball starts at x z facing yaw, pushes for 240 frames
const fs = require('fs'), path = require('path'), K = require('../sim.js');
const [st, X, Z, YAW, TOP] = [process.argv[2] || 'S015', +(process.argv[3] || -32), +(process.argv[4] || -125), +(process.argv[5] || 0), +(process.argv[6] || 31.2)];
const play = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'data/' + st + '/play.json'), 'utf8'));
function lump(S, R, n, seed) {
  const names = Object.keys(play.info).filter(k => play.info[k].ibi && play.info[k].ibi.length && S.objs.some(o => o.n === k && o.state === 'map' && o.maxlen < R * 1.6 && o.maxlen > R * 0.3)); let r = seed * 9301 + 49297; const rnd = () => (r = (r * 9301 + 49297) % 233280) / 233280;
  for (let i = 0; i < n; i++) { const nm = names[Math.floor(rnd() * names.length)], o = S.objs.find(q => q.n === nm && q.state === 'map'); if (!o) continue;
    const az = rnd() * 2 * Math.PI, el = (rnd() - 0.5) * 2.6, dir = [Math.cos(el) * Math.sin(az), Math.sin(el), Math.cos(el) * Math.cos(az)];
    const v0 = S.volume, d0 = S.diam; o.pos = S.pos.map((c, k) => c + dir[k] * R * 1.0); o.addRatio = 0; K.attachMono(S, o, dir.map(v => v * R)); S.volume = v0; S.diam = d0; }
}
function run(D, dx, dyaw, lumps, seed, dash) {
  const S = K.create(play, { set: 'S' }); for (let i = 0; i < 10; i++) K.step(S, {});
  S.diam = D; S.volume = (4 * Math.PI / 3) * Math.pow((D - 0.02) / 200, 3); for (const s of S.stoppers) S.erased[s[1]] = D >= s[0];
  const R = K.radius(S), y = (YAW * Math.PI) / 180, fx = Math.sin(y), fz = Math.cos(y); S.won = true; S.target = null; for (const o of S.objs) if (o.state === 'map' && Math.hypot(o.pos[0] - X, o.pos[2] - Z) < 130) o.state = 'gone';
  S.pos = [X + dx * fz, R + 0.05, Z - dx * fx]; S.yaw = y + dyaw; S.v = [0, 0]; if (lumps) lump(S, R, lumps, seed);
  let maxB = 0, sink = 1e9, cl = 0, land = null;
  for (let f = 0; f < 300; f++) { K.step(S, { L: 1, R: 1, dash: !!dash && f % 5 === 0 }); if (S.cw.on) cl++; const b = S.pos[1] - K.radius(S); maxB = Math.max(maxB, b); if (process.env.TRACE && f % 3 === 0) console.log(f, S.pos.map(v => v.toFixed(1)).join(' '), 'b', b.toFixed(1), 'cw', S.cw.on, 'edge', S.edgeHit, 'spd', S.speed.toFixed(2), 'hold', S.holdIn); if (land === null && S.grounded && b > TOP - 1) { land = f; break; } if (b < TOP - 3) sink = Math.min(sink, wallDist(S)); }
  return { land, maxB: +maxB.toFixed(1), cl, sink: +(sink / R).toFixed(2) };
}
// distance from the centre to the nearest vertical wall polygon, as a share of the radius below
function wallDist(S) { const T = S.hit.tris; let m = 1e9; const c = S.pos; for (let i = 0; i < T.length; i += 9) { const a = [T[i], T[i + 1], T[i + 2]], u = [T[i + 3] - a[0], T[i + 4] - a[1], T[i + 5] - a[2]], v = [T[i + 6] - a[0], T[i + 7] - a[1], T[i + 8] - a[2]]; let n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]]; const l = Math.hypot(...n) || 1; if (Math.abs(n[1] / l) > 0.3) continue; const d = Math.abs((c[0] - a[0]) * n[0] + (c[1] - a[1]) * n[1] + (c[2] - a[2]) * n[2]) / l; if (d > m) continue; const x = [T[i], T[i + 3], T[i + 6]], z = [T[i + 2], T[i + 5], T[i + 8]], yy = [T[i + 1], T[i + 4], T[i + 7]]; if (c[0] < Math.min(...x) - d - 0.01 || c[0] > Math.max(...x) + d + 0.01 || c[2] < Math.min(...z) - d - 0.01 || c[2] > Math.max(...z) + d + 0.01 || c[1] > Math.max(...yy)) continue; m = d; } return m; }
if (process.env.ONE) { console.log(run(...process.env.ONE.split(',').map(Number))); process.exit(0); }
for (const D of (process.env.DS || '33,37,41.5,44,46.4,48.2,55').split(',').map(Number)) for (const L of [0, 4, 10]) {
  let n = 0, up = 0, deep = 0, worst = 1; for (const dx of [0, 8, -8]) for (const dy of [0, 0.25, -0.25]) for (const seed of L ? [1, 2, 3, 4] : [1]) for (const dash of [0, 1]) { const r = run(D, dx, dy, L, seed, dash); n++; if (r.land !== null) up++; if (r.sink < 0.6) deep++; worst = Math.min(worst, r.sink); }
  console.log(`${st} D ${D} lumps ${L}: on top ${up}/${n}, centre closer than 0.6 R ${deep}, closest ${worst} R`);
}
