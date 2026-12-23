// The public release: the program only, no files from the game. Players add those from their own IPA (import.html).
// node tools/make_release.js <output folder>
'use strict';
const fs = require('fs'), path = require('path'), root = path.join(__dirname, '..'), out = process.argv[2]; if (!out) { console.error('usage: node tools/make_release.js <output folder>'); process.exit(1); }
const FILES = ['index.html', 'menu.html', 'game.html', 'import.html', 'ui.css', 'pack.js', 'ipa.js', 'imp_intro.js', 'import_worker.js', 'audio.js', 'game.js', 'galaga.js', 'pacman.js', 'intro.js', 'lang.js', 'ko.js', 'load.js', 'menu.js', 'pad.js', 'pause.js', 'sim.js', 'text.js', 'thumb.js', 'serve.py', 'serve.bat', '.nojekyll'];
const FONTS = ['fonts/MPLUSRounded1c-Bold.ttf', 'fonts/OFL.txt'];
const FANART = ['ui/GAMEDT2x/GiOUJI_NS.png', 'ui/GAMEDT2x/OUJI_TIRED_PUFF.png', 'art/nonny/RE.png', 'art/nonny/PORT_J.png', 'art/nonny/CRASH.png', 'art/nonny/KO.png'];   // drawn by Nonny for this port, not in the IPA
const imp = fs.readdirSync(path.join(root, 'imp')).filter(f => f.endsWith('.js')).map(f => 'imp/' + f); let n = 0, size = 0;
const ICONS = ['icon180.png', 'icon192.png', 'icon512.png', 'icon512m.png'], put = (f, b) => { const to = path.join(out, f); fs.mkdirSync(path.dirname(to), { recursive: true }); fs.writeFileSync(to, b); n++; size += b.length; };
const HEAD = '<link rel="manifest" href="manifest.webmanifest"><link rel="icon" href="icon192.png"><link rel="apple-touch-icon" href="icon180.png"><meta name="theme-color" content="#120a26"><meta name="apple-mobile-web-app-capable" content="yes"><script>if ("serviceWorker" in navigator) navigator.serviceWorker.register("sw.js").catch(() => {});</script>';
for (const f of FILES.concat(imp, FONTS, FANART)) {
  let b = fs.readFileSync(path.join(root, f));
  if (f === 'menu.html' || f === 'game.html') { const s = b.toString('utf8'), t = s.replace(/<script src="pack\.js/, '<script>window.KNOGAME = 1;</script>\n$&'); if (t === s) throw new Error('no pack.js tag in ' + f); b = Buffer.from(t); }
  if (f.endsWith('.html')) b = Buffer.from(b.toString('utf8').replace('</head>', HEAD + '</head>'));   // installable, and playable offline
  put(f, b);
}
const made = FILES.concat(imp, FONTS, FANART, ICONS, ['manifest.webmanifest']), hash = require('crypto').createHash('sha256'); for (const f of ICONS.concat('manifest.webmanifest')) put(f, fs.readFileSync(path.join(root, 'release', f)));
for (const f of made) hash.update(fs.readFileSync(path.join(out, f)));
put('sw.js', Buffer.from(fs.readFileSync(path.join(root, 'release/sw.js'), 'utf8').replace('__VERSION__', 'kport-' + hash.digest('hex').slice(0, 12)).replace('__FILES__', JSON.stringify(made.filter(f => !/^\.|^serve/.test(f))))));
// every script and style sheet the pages name has to be in the folder
for (const f of FILES.filter(f => f.endsWith('.html'))) for (const m of fs.readFileSync(path.join(out, f), 'utf8').matchAll(/(?:src|href)="([\w./-]+\.(?:js|css|html))/g)) if (!fs.existsSync(path.join(out, m[1]))) { console.error('MISSING ' + m[1] + ' (named in ' + f + ')'); process.exitCode = 1; }
console.log(n + ' files, ' + Math.round(size / 1024) + ' KB in ' + out);
