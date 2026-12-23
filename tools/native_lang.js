// Writes native/klang.h: the port's own texts of lang.js for the native version. node tools/native_lang.js
const fs = require('fs'), path = require('path'), root = path.join(__dirname, '..'), s = fs.readFileSync(path.join(root, 'lang.js'), 'utf8');
const a = s.indexOf('T = {') + 4, b = s.indexOf('\n  };', a) + 4, T = new Function('return ' + s.slice(a, b))(), q = t => '"' + t.replace(/\\/g, '\\\\').replace(/"/g, '\\"').replace(/\n/g, '\\n') + '"';
fs.writeFileSync(path.join(root, 'native/klang.h'), '/* made by tools/native_lang.js from lang.js: English, French, German, Italian, Spanish, Japanese */\nstatic const char *const KLANG[][6] = {\n' + Object.keys(T).map(k => '  { ' + [k, ...T[k]].map(q).join(', ') + ' },').join('\n') + '\n};\n'); console.log(Object.keys(T).length + ' texts');
