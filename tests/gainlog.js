// Per-pickup size gains against a log of the original (P15): frame, size in mm, name of the last object, read from the Big City record video by the local model. node tests/gainlog.js <log> <stage>
const fs = require('fs'), K = require('../sim.js'), st = process.argv[3] || 'S020', P = JSON.parse(fs.readFileSync(__dirname + '/../data/' + st + '/play.json'));
const S = K.create(P, { set: 'T', noTarget: true }), V = d => 4 * Math.PI / 3 * Math.pow((d - 0.02) / 200, 3), D = v => 200 * Math.cbrt(3 * v / (4 * Math.PI)) + 0.02;
const by = {}; for (const o of S.objs) { const l = (S.info[o.n].label || o.n); (by[l] = by[l] || new Map()).set((o.boxvol * o.addRatio).toFixed(6), o.n); }
const L = fs.readFileSync(process.argv[2], 'utf8').trim().split('\n').map(l => l.split('\t')).map(a => [+a[0], +a[1], a[2] || '']); let pred = S.volume, off = 0;
console.log('addRows', JSON.stringify(S.addRows), 'start', S.diam);
for (let i = 1; i < L.length; i++) { const [f, d, raw] = L[i], d0 = L[i - 1][1], t = raw.replace(/^\?+[a-zA-Z]?|\?.*$/g, '').trim(), lab = Object.keys(by).filter(k => t.length > 3 && k.endsWith(t)); if (!lab.length) { console.log(f, d0, d, raw, 'no match'); continue; }
  let best = null; for (const l of lab) for (const [v, n] of by[l]) for (let k = 1; k <= 3; k++) { const lo = D(V(d0 / 10) + k * v) * 10, hi = D(V((d0 + 1) / 10) + k * v) * 10, e = d + 1 <= lo ? d + 1 - lo : d >= hi ? d - hi : 0; if (!best || Math.abs(e) < Math.abs(best.e)) best = { e, n, k, l }; }
  console.log(f, d0, '->', d, best.l, best.n, 'x' + best.k, Math.abs(best.e) < 1e-9 ? 'ok' : 'off by ' + best.e.toFixed(2) + ' mm'); }
