// A208: start camera row per stage. Expected rows were read off the first gameplay frame of the reference Time Attack videos (ball width against the row geometry, 48 degree horizontal view).
const fs = require('fs'), path = require('path'), K = require('../sim.js');
const want = { S001: 0, S008: 1, S009: 3, S013: 7, S016: 2, S018: 1, S019: 5, S004: 2, S017: 3, S005: 4, S020: 11 };
let bad = 0;
for (const [st, row] of Object.entries(want)) {
  const m = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'data', st, 'play.json'))).mis;
  const diam = m.mission_floats[8] + 0.02, got = K.cameraRow({ cam: m.camera, diam });
  const ok = got === row; if (!ok) bad++; console.log(st, 'start', m.mission_floats[8], 'row', got, 'want', row, ok ? 'ok' : 'BAD');
}
console.log(bad ? 'FAIL' : 'PASS'); process.exit(bad ? 1 : 0);
