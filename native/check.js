// Compiles the C importer pieces and compares each with the JavaScript on the real app files: node native/check.js <decrypted.ipa>
// kdat: .dat container, kimg: images, kmdl: models, kcaf: sound (IMA4 and PCM). kpack (the KPK1 pack) and kjson are readers for the finished pack.
const fs = require('fs'), path = require('path'), os = require('os'), cp = require('child_process'), root = path.join(__dirname, '..');
const K = require(path.join(root, 'ipa.js')), D = require(path.join(root, 'imp/audio_caf.js')), M = require(path.join(root, 'imp/imp_models.js')), tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'knat'));
const bin = {}; for (const n of ['kdat', 'kimg', 'kmdl', 'kcaf', 'kpack', 'kjson']) { bin[n] = path.join(tmp, n); const g = cp.spawnSync('gcc', ['-O2', '-std=c99', '-Wall', '-DKCAF_MAIN', '-o', bin[n], path.join(__dirname, n + '.c'), '-lm'], { encoding: 'utf8' }); if (g.status) { console.log('gcc ' + n + ': ' + g.stderr); process.exit(1); } }
const fnv = u8 => { let h = 0xcbf29ce484222325n; for (let i = 0; i < u8.length; i++) { h ^= BigInt(u8[i]); h = (h * 0x100000001b3n) & 0xffffffffffffffffn; } return h.toString(16).padStart(16, '0'); };
const run = (n, a) => { const q = cp.spawnSync(bin[n], a, { encoding: 'utf8', maxBuffer: 1 << 26 }); return q.status === 0 ? q.stdout.trim() : 'EXIT ' + q.status + ' ' + q.stdout; };
(async () => {
  const app = K.appFromZip(new Uint8Array(fs.readFileSync(process.argv[2]))), tot = {}, bad = {}; const cmp = (n, label, got, want) => { tot[n] = (tot[n] || 0) + 1; if (got !== want) { bad[n] = (bad[n] || 0) + 1; if (bad[n] < 4) console.log(n + ' ' + label + ': got ' + got.slice(0, 200) + ' want ' + want.slice(0, 200)); } }, f = path.join(tmp, 'f');
  for (const n of app.list().filter(n => /^S0(01|08|15)(MAPM|OBJM|MAPT|MLST)\.dat$/.test(n))) {
    const u = await app.read(n), ch = K.datParse(u); fs.writeFileSync(f, u); cmp('kdat', n, run('kdat', [f]), ['N ' + ch.length].concat(ch.map(c => c.type + ' ' + c.name + ' ' + c.off + ' ' + c.size + ' ' + fnv(c.payload))).join('\n'));
    for (const c of ch.filter(c => c.type === 1).slice(0, 6)) { const im = K.imageDecode(c.payload); cmp('kimg', n + ':' + c.name, run('kimg', [f, c.name]), im.w + ' ' + im.h + ' ' + fnv(im.rgba)); }
    for (const c of ch.filter(c => c.type === 2).slice(0, 6)) { const m = M.mdlParse(c.payload), F = a => fnv(new Uint8Array(new Float32Array(a.flat()).buffer)); cmp('kmdl', n + ':' + c.name, run('kmdl', [f, c.name]), ['V ' + m.pos.length, 'S ' + m.subs.length].concat(m.subs.map(s => 'T ' + s.tex + ' ' + s.tris.length), ['HP ' + F(m.pos), 'HN ' + F(m.nrm), 'HU ' + F(m.uv), 'HT ' + fnv(new Uint8Array(new Uint16Array(m.subs.flatMap(s => s.tris)).buffer))]).join('\n')); }
  }
  for (const n of app.list().filter(n => /\.caf$/.test(n)).filter((q, i) => i % 9 === 0)) {
    const u = await app.read(n), d = D.decodeCaf(u), b = new Uint8Array(d.frames * d.channels * 2); let o = 0; fs.writeFileSync(f, u);
    for (let c = 0; c < d.channels; c++) for (let i = 0; i < d.frames; i++) { const v = Math.max(-32768, Math.min(32767, Math.floor(d.data[c][i] * 32768 + 0.5))); b[o++] = v & 255; b[o++] = (v >> 8) & 255; }
    cmp('kcaf', n, run('kcaf', [f]), d.sampleRate + ' ' + d.channels + ' ' + d.frames + ' ' + fnv(b));
  }
  for (const n in tot) console.log(n, tot[n] + ' checks, ' + (bad[n] || 0) + ' bad'); process.exit(Object.keys(bad).length ? 1 : 0);
})();
