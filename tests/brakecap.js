// A186: from 200 m up a full-speed ball stops within about 30 frames of braking (the S006 table's last rows would take hundreds); below that the table is untouched.
const fs = require('fs'), path = require('path'), K = require('../sim.js');
const play = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'data', 'S006', 'play.json')));
function stop(diam, noCap) {
  const S = K.create(play, { noTarget: true, ray: false }); for (let i = 0; i < 60; i++) K.step(S, { fwd: 0, turn: 0 });
  S.volume = 4 / 3 * Math.PI * Math.pow((diam - 0.02) / 200, 3); S.diam = diam; S.pos = [S.pos[0], 3 + diam / 2 + 2000, S.pos[2]]; S.noObjs = true; S.noBrakeCap = !!noCap; S.yaw = 0; S.grounded = true;
  const tp = K.tableParams(S), vmax = tp.speed * tp.rF; S.v = [0, vmax]; S.speed = vmax;
  let f = 0; for (; f < 600; f++) { K.step(S, { fwd: -1, turn: 0 }); S.pos[1] = Math.max(S.pos[1], 0); if (Math.hypot(S.v[0], S.v[1]) < 0.05 * vmax) break; }
  return f;
}
let bad = 0; const chk = (c, m) => { console.log(c ? 'ok  ' : 'FAIL', m); if (!c) bad++; };
const big = stop(100000), bigOld = stop(100000, true), mid = stop(34000), small = stop(500), smallOld = stop(500, true);
console.log({ big, bigOld, mid, small, smallOld });
chk(big <= 40, '1 km stops in ' + big + ' frames'); chk(bigOld > big, 'without the cap it takes ' + bigOld); chk(small === smallOld, 'a 5 m ball is untouched');
process.exit(bad ? 1 : 0);
