// Space Colony gateways (A232): a 40 and 50 m ball is stopped at the first doorway in Classic and goes through with the Amore switch; a ball that is big enough still rolls the blades up
const fs = require('fs'), path = require('path'), K = require('../sim.js');
const play = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'data', 'S013', 'play.json')));
function run(diam, pass, dir) {
  const S = K.create(play, { noTarget: true, set: 'T' }); S.gatePass = pass; S.noCrumble = true; K.setVvol(S, 0);
  S.volume = 4 / 3 * Math.PI * Math.pow(diam / 200, 3); S.diam = K.diamFromVol(S.volume); for (const o of S.objs) if (o.n !== 'COLGATE') o.state = 'gone';   // only the doorway is in question
  S.pos = [66777 - dir * 12000, 0, -81790]; const g = K.groundAt(S.G, S.pos[0], S.pos[2], 0); S.pos[1] = g + S.diam / 2 + 1; S.yaw = dir * Math.PI / 2; const x0 = S.pos[0];
  let far = -1e9; for (let f = 0; f < 900; f++) { K.step(S, { fwd: 1, turn: 0 }); far = Math.max(far, dir * (S.pos[0] - 66777)); }
  return { start: Math.round(dir * (x0 - 66777)), far: Math.round(far), ground: Math.round(g), picked: S.picked };
}
let bad = 0; const chk = (c, m, x) => { console.log(c ? 'ok  ' : 'FAIL', m, JSON.stringify(x)); if (!c) bad++; };
for (const dir of [1, -1]) {
  const at = (d, p) => run(d, p, dir), c40 = at(4000, false), c50 = at(5000, false), a40 = at(4000, true), a50 = at(5000, true), c35 = at(3500, false), c54 = at(5400, false), a54 = at(5400, true);
  if (dir === 1) chk(c40.far < 0, 'Classic: 40 m is stopped', c40); chk(c50.far < 0, 'Classic: 50 m is stopped', c50); chk(a40.far > 20000 && a50.far > 20000, 'Amore: 40 and 50 m go through', [a40, a50]); chk(a50.picked === 0, 'the blades stay where they are', a50.picked);
  chk(c35.far > 20000, 'Classic: 35 m fits', c35); chk(c54.picked === 3 && a54.picked === 3, '54 m rolls the blades up in both', [c54, a54]);
}
process.exit(bad ? 1 : 0);
