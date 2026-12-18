// Pass-through sweep (tester 2026-12-09, A173): roll at a wall box from many angles and heights near the climb limit, with and without dash taps,
// and report any frame where the ball centre is inside the box or under the floor. Usage: node tests/clip.js [stage] [diamScale]
const fs = require('fs'), path = require('path'), K = require('../sim.js');
const st = process.argv[2] || 'S001', scale = parseFloat(process.argv[3] || '1');
const play = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'data/' + st + '/play.json'), 'utf8'));
const LUMP = process.argv[4] ? parseInt(process.argv[4]) : 0;   // number of lumps (objects with distortion tips) glued on the ball at seeded directions
function lump(S, R, seed) {
  const names = Object.keys(play.info).filter(k => play.info[k].ibi && play.info[k].ibi.length); let r = seed * 9301 + 49297;
  const rnd = () => (r = (r * 9301 + 49297) % 233280) / 233280;
  for (let i = 0; i < LUMP; i++) {
    const nm = names[Math.floor(rnd() * names.length)], o = S.objs.find(q => q.n === nm && q.state !== 'ball'); if (!o) continue;
    const az = rnd() * 2 * Math.PI, el = (rnd() - 0.5) * 1.6, dir = [Math.cos(el) * Math.sin(az), Math.sin(el), Math.cos(el) * Math.cos(az)], len = 1.1 + rnd() * 0.5;
    const tip = S.info[o.n].ibi.reduce((a, p) => Math.hypot(...p) > Math.hypot(...a) ? p : a);
    o.state = 'ball'; o.lrot = [1, 0, 0, 0, 1, 0, 0, 0, 1]; o.lpos = dir.map((v, k) => v * len * R - tip[k]); o.addVol = o.addVol || 1; o.crumbleVol = 1e12; S.attached.push(o); S.ibiList.push(o);
  }
}
function run(Hr, ang, dashMode, wid, seed) {
  const S = K.create(play, {}); for (let i = 0; i < 120; i++) K.step(S, {});
  if (scale !== 1) { const r0 = K.radius(S); S.diam *= scale; S.volume = (4 * Math.PI / 3) * Math.pow((S.diam - 0.02) / 200, 3); S.pos[1] += K.radius(S) - r0; }   // the volume has to follow the diameter, or the next pickup puts the old size back (found 2026-12-18: scales above 6 were false alarms)
  if (LUMP) lump(S, K.radius(S), seed);
  const R = K.radius(S), D = 2 * R, H = Hr * D, fl = S.pos[1] - R, yaw = S.yaw + ang, fx = Math.sin(S.yaw), fz = Math.cos(S.yaw), d = R + 12;
  const bx = S.pos[0] + fx * d, bz = S.pos[2] + fz * d, c = Math.cos(S.yaw), sn = Math.sin(S.yaw);
  S.objs.push({ n: 'BOX', state: 'map', catchMm: 1e7, pos: [bx, fl, bz], rot: [fz, 0, fx, 0, 1, 0, -fx, 0, fz], lo: [-wid, 0, 0], hi: [wid, H, 40], top: fl + H, maxlen: 80, layer: 0, hitOff: 0 });
  S.yaw = yaw;
  let bad = null, climbed = 0;
  for (let f = 0; f < 150 && !bad; f++) {
    const dash = dashMode === 1 ? (f % 9 < 2) : dashMode === 2 ? (f % 5 === 0) : false;
    K.step(S, { fwd: 1, turn: 0, dash });
    if (S.cw.on) climbed++;
    if (process.env.TRACE) { const px=S.pos[0]-bx,pz=S.pos[2]-bz; console.log(f, 'lz', (px*fx+pz*fz).toFixed(1), 'lx', (px*fz-pz*fx).toFixed(1), 'y', (S.pos[1]-R-fl).toFixed(1), 'cw', S.cw.on, 'gr', S.grounded, 'vy', S.vy.toFixed(2), 'R', K.radius(S).toFixed(2)); }
    const px = S.pos[0] - bx, pz = S.pos[2] - bz, lx = px * fz - pz * fx, lz = px * fx + pz * fz, y = S.pos[1] - R;   // local frame: z along the roll direction
    if (Math.abs(lx) < wid - 0.5 && lz > 0.7 * R && lz < 39 && y < fl + H - 0.3 * R && S.pos[1] > fl) bad = { f, lx: lx.toFixed(1), lz: lz.toFixed(1), y: (y - fl).toFixed(1), H: H.toFixed(1), R: R.toFixed(1) };   // centre well inside the front face with the ball bottom well under the top
    if (S.pos[1] < fl - 3) bad = { f, fall: (S.pos[1] - fl).toFixed(1) };
  }
  return { bad, climbed };
}
if (process.env.ONE) { const a = process.env.ONE.split(',').map(Number); console.log(JSON.stringify(run(...a))); process.exit(0); }
let n = 0, nb = 0; const out = [], byHr = {};
for (const Hr of [0.45, 0.55, 0.65, 0.7, 0.75, 0.85, 1.0, 1.2]) for (const ang of [0, 0.2, -0.2, 0.5, -0.5, 0.9]) for (const dm of [0, 1, 2]) for (const wid of [30, 6]) for (const seed of (LUMP ? [1, 2, 3] : [1])) {
  const r = run(Hr, ang, dm, wid, seed); n++; if (r.bad) { nb++; byHr[Hr] = (byHr[Hr] || 0) + 1; if (out.length < 14) out.push(JSON.stringify({ Hr, ang, dm, wid, seed, ...r.bad })); }
}
console.log(st, 'runs', n, 'pass-through', nb, 'by box height / diameter', JSON.stringify(byHr)); out.forEach(l => console.log(l));
process.exit(nb ? 1 : 0);
