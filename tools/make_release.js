// The public release: the program only, no files from the game. Players add those from their own IPA (import.html).
// node tools/make_release.js <output folder>
'use strict';
const fs = require('fs'), path = require('path'), root = path.join(__dirname, '..'), out = process.argv[2]; if (!out) { console.error('usage: node tools/make_release.js <output folder>'); process.exit(1); }
const FILES = ['index.html', 'menu.html', 'game.html', 'import.html', 'ui.css', 'pack.js', 'ipa.js', 'imp_intro.js', 'import_worker.js', 'audio.js', 'game.js', 'galaga.js', 'pacman.js', 'intro.js', 'lang.js', 'load.js', 'menu.js', 'pad.js', 'sim.js', 'text.js', 'thumb.js', 'serve.py', 'serve.bat', '.nojekyll'];
const FANART = ['ui/GAMEDT2x/GiOUJI_NS.png', 'ui/GAMEDT2x/OUJI_TIRED_PUFF.png'];   // drawn by Nonny for this port, not in the IPA
const imp = fs.readdirSync(path.join(root, 'imp')).filter(f => f.endsWith('.js')).map(f => 'imp/' + f); let n = 0, size = 0;
for (const f of FILES.concat(imp, FANART)) {
  let b = fs.readFileSync(path.join(root, f)); const to = path.join(out, f); fs.mkdirSync(path.dirname(to), { recursive: true });
  if (f === 'menu.html' || f === 'game.html') { const s = b.toString('utf8'), t = s.replace(/<script src="pack\.js/, '<script>window.KNOGAME = 1;</script>\n$&'); if (t === s) throw new Error('no pack.js tag in ' + f); b = Buffer.from(t.replace('<a href="viewer.html"><button>Viewer</button></a>', '')); }
  fs.writeFileSync(to, b); n++; size += b.length;
}
// every script and style sheet the pages name has to be in the folder
for (const f of FILES.filter(f => f.endsWith('.html'))) for (const m of fs.readFileSync(path.join(out, f), 'utf8').matchAll(/(?:src|href)="([\w./-]+\.(?:js|css|html))/g)) if (!fs.existsSync(path.join(out, m[1]))) { console.error('MISSING ' + m[1] + ' (named in ' + f + ')'); process.exitCode = 1; }
console.log(n + ' files, ' + Math.round(size / 1024) + ' KB in ' + out);
