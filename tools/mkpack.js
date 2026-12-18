// Build a KPK1 data pack from the converted files: node tools/mkpack.js out.kpk [dir ...]  (default dirs: data audio ui)
// Same bytes for the same input (names sorted). See pack.js and docs/NATIVE_PLAN.md.
const fs = require('fs'), path = require('path'), { build } = require('../pack.js');
const out = process.argv[2], dirs = process.argv.slice(3); if (!out) { console.error('usage: node tools/mkpack.js out.kpk [dir ...]'); process.exit(2); }
const root = path.join(__dirname, '..'), entries = [];
for (const d of (dirs.length ? dirs : ['data', 'audio', 'ui'])) (function walk(d2) { for (const f of fs.readdirSync(path.join(root, d2), { withFileTypes: true })) { const rel = d2 + '/' + f.name; if (f.isDirectory()) walk(rel); else entries.push({ name: rel, data: fs.readFileSync(path.join(root, rel)) }); } })(d);
const buf = build(entries); fs.writeFileSync(out, buf); console.log(entries.length + ' files, ' + (buf.length / 1048576).toFixed(1) + ' MB -> ' + out);
