// Zoom-out sizes against the testers' list of the original (A110, 2026-12-19): each stage grown from its start size, 1 mm at a time
const fs = require('fs'), K = require('../sim.js'); let bad = 0;
const want = { S001: [7, 10, 20, 30, 50, 75, 120], S002: null, S004: [200, 300, 500], S005: [100, 180, 230], S012: null };
for (const st in want) {
  const S = K.create(JSON.parse(fs.readFileSync(__dirname + '/../data/' + st + '/play.json')), {}); let cur = K.cameraRow(S); const out = [], d0 = S.diam;
  for (let d = d0; d < d0 * 30; d += 0.1) { S.diam = d; const n = K.cameraNext(S, cur); if (n !== cur) { out.push(Math.floor(d)); cur = n; } }
  const w = want[st], ok = !w || w.every((v, i) => out[i] === v); if (!ok) bad++; console.log(ok ? 'ok  ' : 'FAIL', st, 'start', d0.toFixed(1), 'zooms at', out.join(' '));
}
process.exit(bad);
