// The simulation gives the same bits on every machine: node native/sim/bits.js [--write]. Inputs come from whole numbers only, and the results are compared with bits.json, made on Linux x64.
// check_sim.js cannot do this on a Mac: it compares with sim.js, and there the sin and cos of Node itself end in other digits.
const fs = require('fs'), path = require('path'), os = require('os'), cp = require('child_process'), crypto = require('crypto'), root = path.join(__dirname, '../..'), REF = path.join(__dirname, 'bits.json'), N = 900;
const bin = path.join(fs.mkdtempSync(path.join(os.tmpdir(), 'kbits')), process.platform === 'win32' ? 'simrun.exe' : 'simrun'), g = cp.spawnSync(process.env.CC || 'cc', ['-O2', '-std=c99', '-ffp-contract=off', '-o', bin, 'simrun.c', 'ksim.c', '-lm'], { cwd: __dirname, encoding: 'utf8' }); if (g.status) { console.log(g.stderr); process.exit(1); }
const ref = process.argv[2] === '--write' ? null : JSON.parse(fs.readFileSync(REF, 'utf8')), got = {}; let bad = 0;
for (let st = 1; st <= 21; st++) for (const sw of [0, 193]) {
  const s = 'S' + String(st).padStart(3, '0'), file = path.join(root, 'data', s, 'play.json'); let seed = st * 7919 + sw; const rnd = n => (seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0, (seed >>> 8) % n), u = () => (rnd(257) - 128) / 128;
  const lines = []; let cur = [0, 1, 1, 0, 0, -1, 0, 0, 1], left = 60;
  for (let f = 0; f < N; f++) { if (left-- <= 0) { left = 10 + rnd(70); const m = rnd(5), a = rnd(3) ? 1 : u(); cur = m === 0 ? [0, a, a, 0, 0, -1, rnd(4) ? 0 : 1, 0, 1] : m === 1 ? [1, a, u(), 0, 0, -1, 0, 0, -1] : m === 2 ? [2, u(), u(), 0, 0, -1, 0, 0, -1] : m === 3 ? [3, u(), u(), u(), u(), -1, 0, 0, -1] : [4, u(), u(), 0, 0, -1, 0, 0, -1]; } cur[7] = rnd(250) ? 0 : 1; lines.push(cur.join(' ')); }
  const q = cp.spawnSync(bin, [file, sw ? 'S' : 'T', '0', sw ? '0' : '1', String(sw)], { input: lines.join('\n') + '\n', maxBuffer: 1 << 28 }), k = s + '.' + sw, h = crypto.createHash('sha256').update(q.stdout).digest('hex').slice(0, 24); got[k] = h;
  if (q.status || q.stdout.length < N * 8) { bad++; console.log('FAIL', k, 'stopped', q.status, q.stdout.length); } else if (ref && ref[k] !== h) { bad++; console.log('DIFF', k); }
}
if (!ref) fs.writeFileSync(REF, JSON.stringify(got, null, 0) + '\n'); console.log(Object.keys(got).length + ' runs, ' + bad + ' differ'); process.exit(bad ? 1 : 0);
