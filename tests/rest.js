// Slide check (A151): a ball that is left alone for 10 s on each stage's start floor must not drift. Slopes slide it only through gravity and the ground rays. Usage: node tests/rest.js
const fs = require('fs'), path = require('path'), K = require('../sim.js');
let bad = 0;
for (let n = 1; n <= 21; n++) {
  const st = 'S' + String(n).padStart(3, '0'), play = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'data', st, 'play.json'), 'utf8'));
  const S = K.create(play, { noTarget: true }); for (let i = 0; i < 60; i++) K.step(S, {});
  const p0 = S.pos.slice(); let maxd = 0; for (let f = 0; f < 300; f++) { K.step(S, {}); maxd = Math.max(maxd, Math.hypot(S.pos[0] - p0[0], S.pos[2] - p0[2])); }
  const R = K.radius(S), ok = maxd < 0.02 * R + 0.05; if (!ok) bad++;
  console.log(st, 'drift in 10 s', maxd.toFixed(3), 'cm', 'ball', S.diam.toFixed(1), 'grounded', S.grounded, ok ? '' : 'FAIL');
}
console.log(bad ? 'FAIL' : 'PASS'); process.exit(bad ? 1 : 0);
