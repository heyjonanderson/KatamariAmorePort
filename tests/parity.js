// The browser runs the same game as the Node tests: the same input for every stage in both, compared to 9 digits (the two V8 versions differ in the last bit of sin, cos and hypot). Catches anything that loads or behaves differently in a browser (A214 was missed for weeks because of that)
const { chromium } = require('playwright'), fs = require('fs'), path = require('path'), K = require('../sim.js');
const F = 900, code = function (KSim, play, set, F) {
  const S = KSim.create(play, { noTarget: true, set }), out = []; let s = 12345; const R = () => { s = (Math.imul(s, 1103515245) + 12345) & 0x7fffffff; return s / 0x7fffffff; };
  let L = 1, Rr = 1; for (let f = 0; f < F; f++) { if (f % 25 === 0) { const t = (R() - 0.5) * 1.2; L = Math.max(-1, Math.min(1, 1 - t)); Rr = Math.max(-1, Math.min(1, 1 + t)); if (R() < 0.08) { L = -L; Rr = -Rr; } } KSim.step(S, { L, R: Rr, dash: f % 200 < 40 }); if (f % 30 === 29) out.push([S.pos[0], S.pos[1], S.pos[2], S.diam, S.picked, S.yaw].join()); }
  return out;
};
(async () => { const b = await chromium.launch(), p = await b.newPage(); let bad = 0; await p.goto('http://localhost:8123/import.html'); await p.addScriptTag({ url: 'sim.js' });
  const keysN = Object.keys(K).sort().join(), keysB = await p.evaluate(() => Object.keys(KSim).sort().join()); if (keysN !== keysB) { bad = 1; console.log('FAIL exports differ'); }
  for (let i = 1; i <= 21; i++) { const st = 'S' + String(i).padStart(3, '0'), play = JSON.parse(fs.readFileSync(path.join(__dirname, '../data', st, 'play.json'))), a = code(K, play, 'T', F), c = await p.evaluate(async ([st, src, F]) => { const play = await (await fetch('data/' + st + '/play.json')).json(); return (0, eval)('(' + src + ')')(KSim, play, 'T', F); }, [st, code.toString(), F]);
    const d = a.findIndex((x, k) => x.split(',').some((v, n) => Math.abs(v - c[k].split(',')[n]) > 1e-9 * Math.max(1, Math.abs(v)) * 100)); if (d >= 0) bad = 1; console.log((d >= 0 ? 'FAIL ' : 'ok   ') + st + (d >= 0 ? ' differs at frame ' + (d * 30 + 29) + '\n   node    ' + a[d] + '\n   browser ' + c[d] : '  end ' + a[a.length - 1])); }
  await b.close(); process.exit(bad); })();
