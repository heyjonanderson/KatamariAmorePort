// Gathers what goes into the clean repo (Katamari-Re-Amore): program, source, tools, tests, and notes, with nothing from the game. Then looks for game content in it.
// node tools/make_repo.js <empty folder>   Exit code 1 when something from the game is found
'use strict';
const fs = require('fs'), path = require('path'), crypto = require('crypto'), root = path.join(__dirname, '..'), out = process.argv[2]; if (!out) { console.error('usage: node tools/make_repo.js <folder>'); process.exit(1); }
const git = require('child_process').execSync('git ls-files', { cwd: root, encoding: 'utf8' }).split('\n').filter(Boolean);
const rel = fs.readFileSync(path.join(__dirname, 'make_release.js'), 'utf8'), FAN = eval(/const FANART = (\[[^\]]*\])/.exec(rel)[1]);   // Nonny's pictures
// left out: the converted game, the export scripts that wrote it from an app folder (the importer replaced them), pages that only work with it, and the sources of ko.js that quote the English
const OUT = [/^(data|audio|ui)\//, /^art\/nonny\/(TITLE_L|GiOUJI3|OUJI_)/, /^tools\/(?!ko\/|make_|mkpack|native_|imp_all)/, /^tools\/ko\/(items|port_keys)\.json$/, /^(viewer|soundtest)\b/, /^release\/(REPO_README|LICENSE|github)/, /^README\.md$/, /^\.github\//];
const files = git.filter(f => FAN.includes(f) || !OUT.some(r => r.test(f)));
const game = new Map(), sha = b => crypto.createHash('sha1').update(b).digest('hex'); for (const f of git) if (/^(data|audio|ui)\//.test(f) && !FAN.includes(f)) game.set(sha(fs.readFileSync(path.join(root, f))), f);
// texts of the game, 24 letters and more, in every language
const say = new Set(), norm = s => s.replace(/\\n/g, ' ').replace(/[\s\0&$]+/g, ' ').trim(), walk = v => { if (typeof v === 'string') { const t = norm(v); if (t.length >= 24 && !/^[\x21-\x7e]+$/.test(t)) say.add(t); } else if (v && typeof v === 'object') for (const k in v) walk(v[k]); };
for (const f of git) if (/^data\/(strings_|.*\/(names|info)_).*\.json$/.test(f)) walk(JSON.parse(fs.readFileSync(path.join(root, f), 'utf8')));
let bad = 0, size = 0; const note = (f, t) => { bad++; console.log('GAME CONTENT  ' + f + '  ' + t); }, keep = [];
for (const f of files) {
  const b = fs.readFileSync(path.join(root, f)); size += b.length; const to = path.join(out, f); fs.mkdirSync(path.dirname(to), { recursive: true }); fs.writeFileSync(to, b); keep.push(f);
  if (game.has(sha(b))) note(f, 'is ' + game.get(sha(b)));
  if (/\.(png|jpe?g|gif|m4a|wav|caf|mp3|bin|dat|ttf|kpk|ipa)$/i.test(f)) { if (!FAN.includes(f) && !/^(native\/(res|android)|release|fonts)\//.test(f)) note(f, 'picture, sound, or data file'); continue; }
  const t = norm(b.toString('utf8').replace(/['"`]\s*\+\s*['"`]/g, '')); for (const s of say) if (t.includes(s)) note(f, JSON.stringify(s.slice(0, 70)));
  const nums = b.toString('utf8').match(/(?:-?\d+\.\d{3,}[,\s]+){40,}/g); if (nums) note(f, nums.length + ' long tables of numbers, look where they come from');
}
for (const [a, b] of [['release/REPO_README.md', 'README.md'], ['release/LICENSE', 'LICENSE'], ['release/github/pages.yml', '.github/workflows/pages.yml']]) { fs.mkdirSync(path.dirname(path.join(out, b)), { recursive: true }); fs.copyFileSync(path.join(root, a), path.join(out, b)); }
fs.writeFileSync(path.join(out, '.gitignore'), '# the game itself: every player adds their own copy, it never goes in here\n/data/\n/audio/\n/ui/*\n!/ui/GAMEDT2x/\n/ui/GAMEDT2x/*\n' + FAN.filter(f => f.startsWith('ui/')).map(f => '!/' + f).join('\n') + '\n*.ipa\n*.kpk\n*.caf\nnode_modules/\n');
console.log(keep.length + ' files, ' + Math.round(size / 1024) + ' KB in ' + out + ', ' + say.size + ' game texts looked for, ' + bad + ' found'); process.exit(bad ? 1 : 0);
