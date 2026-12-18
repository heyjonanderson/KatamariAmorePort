// A186: Big City bridge must not be a wall. A start-size ball (50 m) rolled at the end of the bridge climbs onto the deck and crosses it; with the old 85 m tall box (noBoxFix) it stops at the end.
const fs = require('fs'), path = require('path'), K = require('../sim.js');
const play = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'data', 'S020', 'play.json')));
function run(old) {
  const S = K.create(play, { noTarget: true, noBoxFix: old }), bx = 119249, bz = 76427, D = S.diam;
  S.pos = [bx - 27838 - 4 * D, 2000 + D, bz]; S.yaw = Math.PI / 2;
  for (let i = 0; i < 30; i++) K.step(S, { fwd: 0, turn: 0 });
  let maxX = -1e18; for (let f = 0; f < 1500; f++) { K.step(S, { fwd: 1, turn: 0 }); maxX = Math.max(maxX, S.pos[0]); }
  return maxX;
}
let bad = 0; const chk = (c, m) => { console.log(c ? 'ok  ' : 'FAIL', m); if (!c) bad++; };
const nw = run(false), od = run(true), far = 119249 + 27838;
console.log({ nw: Math.round(nw), od: Math.round(od), far });
chk(nw > far + 2000, 'crosses the whole bridge'); chk(od < far - 20000, 'old box stopped at the end');
process.exit(bad ? 1 : 0);
