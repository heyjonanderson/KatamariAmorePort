// Growth regression (2026-12-09): picking an object up must grow the ball. A trailing comment once swallowed the grow() call and the build shipped with no size gain; game_smoke did not notice.
const fs = require('fs'), K = require('../sim.js'); let bad = 0;
for (const st of ['S001', 'S006', 'S013']) {
  const play = JSON.parse(fs.readFileSync(__dirname + '/../data/' + st + '/play.json', 'utf8')), S = K.create(play, {}); for (let i = 0; i < 60; i++) K.step(S, {});
  const o = S.objs.filter(q => q.state === 'map' && q.catchMm < S.diam * 10 * 0.6 && !q.path).sort((a, b) => Math.hypot(a.pos[0] - S.pos[0], a.pos[2] - S.pos[2]) - Math.hypot(b.pos[0] - S.pos[0], b.pos[2] - S.pos[2]))[0];
  const d0 = S.diam; S.pos[0] = o.pos[0] - 30 * Math.sin(0.5); S.pos[2] = o.pos[2] - 30 * Math.cos(0.5); S.yaw = 0.5;
  for (let f = 0; f < 120; f++) K.step(S, { fwd: 1, turn: 0 });
  const ok = S.attached.length > 0 && S.diam > d0; if (!ok) bad++; console.log(st, o.n, d0.toFixed(2), '->', S.diam.toFixed(2), 'attached', S.attached.length, ok ? 'ok' : 'FAIL');
}
process.exit(bad ? 1 : 0);
