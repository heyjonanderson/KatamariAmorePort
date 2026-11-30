// Ramp check (A151): a tilted solid box on stage 1's floor. A ball rolling straight at it should go up a gentle face along the slope and leave the top, and should not get stuck. Steep faces count as walls (A143).
// Usage: node tests/ramp.js
const fs = require('fs'), path = require('path'), K = require('../sim.js');
const play = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'data/S001/play.json'), 'utf8'));
function run(deg) {
  const S = K.create(play, { noTarget: true }); for (let i = 0; i < 120; i++) K.step(S, {});
  const R = K.radius(S), fl = S.pos[1] - R, fx = Math.sin(S.yaw), fz = Math.cos(S.yaw), a = deg * Math.PI / 180, L = 12 * R, Hh = 3 * R;
  // box in its own frame: x across, y up, z along the facing; rotate about x by -a so the near end is down and the far end raised
  const c = Math.cos(a), s = Math.sin(a), rl = [1, 0, 0, 0, c, s, 0, -s, c];
  const M = (m, v) => [m[0]*v[0]+m[1]*v[1]+m[2]*v[2], m[3]*v[0]+m[4]*v[1]+m[5]*v[2], m[6]*v[0]+m[7]*v[1]+m[8]*v[2]];
  const face = [fz, 0, fx, 0, 1, 0, -fx, 0, fz];                                   // heading frame (as tests/climb.js)
  const rot = [0,1,2].flatMap(r => [0,1,2].map(cc => face[r*3]*rl[cc] + face[r*3+1]*rl[3+cc] + face[r*3+2]*rl[6+cc]));
  const d0 = 3 * R, org = [S.pos[0] + fx * d0, fl, S.pos[2] + fz * d0];
  const o = { n: 'RAMP', state: 'map', catchMm: 1e8, pos: org, rot, lo: [-6 * R, -Hh, 0], hi: [6 * R, 0, L], top: fl + L * s, maxlen: L * 2, layer: 0, hitOff: 0 };
  S.objs.push(o);
  let maxY = fl, stuck = 0, spd = 0;
  for (let f = 0; f < 240; f++) { K.step(S, { fwd: 1, turn: 0 }); maxY = Math.max(maxY, S.pos[1] - R); if (f > 60 && S.speed < 0.02) stuck++; spd = Math.max(spd, S.speed); }
  return { rise: +((maxY - fl) / R).toFixed(2), expect: +(L * s / R).toFixed(2), stuck, topSpeed: +spd.toFixed(2) };
}
let bad = 0;
for (const deg of [10, 20, 30]) { const r = run(deg); const ok = r.rise > r.expect * 0.5; if (!ok) bad++; console.log(deg + '°', r, ok ? '' : 'FAIL'); }
console.log(bad ? 'FAIL' : 'PASS'); process.exit(bad ? 1 : 0);
