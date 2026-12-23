// Run every verified importer module in imp/ over the app folder or IPA and report what it builds. Optional second argument writes a KPK1 pack of the result.
//   node tools/imp_all.js <app folder or .ipa> [out.kpk] [--audio]
// --audio adds the game's own sound files (CAF), which the native version plays.
// The modules are checked file by file against data/ by llm/native/vimp.js (kept outside the repo); this is the assembly step of docs/NATIVE_PLAN.md (Route A, step 1).
const fs = require('fs'), path = require('path');
const root = path.join(__dirname, '..'), K = require(path.join(root, 'ipa.js')), { build } = require(path.join(root, 'pack.js'));
const src = process.argv[2], out = process.argv[3], AUDIO = process.argv.includes('--audio'); if (!src) { console.error('usage: node tools/imp_all.js <app folder or .ipa> [out.kpk]'); process.exit(2); }
const walk = (d, pre = '') => fs.readdirSync(d, { withFileTypes: true }).flatMap(e => e.isDirectory() ? walk(path.join(d, e.name), pre + e.name + '/') : [pre + e.name]);
const app = /\.ipa$/i.test(src) ? K.appFromZip(new Uint8Array(fs.readFileSync(src))) : (() => { const names = walk(src); return { list: () => names, read: async n => new Uint8Array(fs.readFileSync(path.join(src, n))) }; })();
const NEEDS_TEX = new Set(['models', 'core']);
(async () => {
  const mods = fs.readdirSync(path.join(root, 'imp')).filter(f => /^imp_.*\.js$/.test(f)).sort(), all = {}; let tex = null;
  for (const f of mods) {
    const name = f.slice(4, -3), m = require(path.join(root, 'imp', f)), ctx = {}; const t0 = Date.now();
    if (NEEDS_TEX.has(name)) ctx.tex = tex || (tex = await K.decodeImages(app));
    const files = await m.build(app, K, ctx); let n = 0; for (const k of Object.keys(files)) { all[k] = files[k]; n++; }
    console.log(name.padEnd(8), String(n).padStart(5), 'files', ((Date.now() - t0) / 1000).toFixed(1) + ' s');
  }
  if (AUDIO) { const c = app.list().filter(n => /^[^/]+\.caf$/.test(n)); for (const n of c) all['audio/' + n] = await app.read(n); console.log('audio'.padEnd(8), String(c.length).padStart(5), 'files'); }   // the original sound files, for the native version: about 216 MB more
  if (out) {
    const entries = Object.keys(all).sort().map(k => ({ name: k, data: typeof all[k] === 'string' ? new TextEncoder().encode(all[k]) : all[k] }));
    const buf = build(entries); fs.writeFileSync(out, buf); console.log(entries.length + ' files, ' + (buf.length / 1048576).toFixed(1) + ' MB -> ' + out);
  } else console.log(Object.keys(all).length + ' files in total');
})().catch(e => { console.error(e); process.exit(1); });
