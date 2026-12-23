// Long random play in every stage: no broken numbers, no fall out of the world, no ball stuck for good, volume books balance. node tests/soak.js [frames] [stage]
const fs = require('fs'), path = require('path'), K = require('../sim.js'), F = +process.argv[2] || 9000, only = process.argv[3]; let bad = 0;
for (let i = 1; i <= 21; i++) { const st = 'S' + String(i).padStart(3, '0'); if (only ? st !== only : i % 7 === 0) continue; const play = JSON.parse(fs.readFileSync(path.join(__dirname, '../data', st, 'play.json')));
  for (const seed of [1, 2]) { const S = K.create(play, { noTarget: true, set: 'E' }); S.timeLimit = Infinity; let s = seed * 7919; const R = () => { s = (Math.imul(s, 1103515245) + 12345) & 0x7fffffff; return s / 0x7fffffff; };
    let L = 1, Rr = 1, falls = 0, nan = -1, still = 0, maxStill = 0, stillAt = null, last = S.pos.slice(), inside = 0, t0 = process.hrtime.bigint(), slow = 0;
    for (let f = 0; f < F; f++) { if (f % 20 === 0) { const t = (R() - 0.5) * (R() < 0.3 ? 4 : 1); L = Math.max(-1, Math.min(1, 1 - t)); Rr = Math.max(-1, Math.min(1, 1 + t)); if (R() < 0.15) { L = -L; Rr = -Rr; } }
      const a = process.hrtime.bigint(); K.step(S, { L, R: Rr, dash: f % 300 < 60 }); const ms = Number(process.hrtime.bigint() - a) / 1e6; if (ms > slow) slow = ms;
      if (S.events.some(e => e.type === 'recover')) falls++; if (!S.pos.every(Number.isFinite) || !Number.isFinite(S.diam) || S.diam <= 0) { nan = f; break; }
      if (f % 30 === 29) { const d = Math.hypot(S.pos[0] - last[0], S.pos[2] - last[2]); if (d < S.diam * 0.05) { still++; if (still > maxStill) { maxStill = still; stillAt = S.pos.map(Math.round).join(',') + ' at ' + S.diam.toFixed(1); } } else still = 0; last = S.pos.slice(); } }
    const v0 = 4 / 3 * Math.PI * Math.pow((S.diam / 2 - 0.01) / 100, 3), book = Math.abs(v0 / (S.volume + (S.vvol || 0)) - 1), ms = Number(process.hrtime.bigint() - t0) / 1e6 / F, ok = nan < 0 && falls === 0 && maxStill < 20 && book < 1e-3; if (!ok) bad = 1;
    console.log((ok ? 'ok   ' : 'FAIL ') + st + ' seed ' + seed + '  ' + S.diam.toFixed(1) + ' cm, picked ' + S.picked + ', falls ' + falls + ', longest still ' + maxStill + ' s' + (maxStill >= 20 ? ' (' + stillAt + ')' : '') + (nan >= 0 ? ', NaN at ' + nan : '') + (book >= 1e-3 ? ', volume off ' + book : '') + '  ' + ms.toFixed(2) + ' ms a step, worst ' + slow.toFixed(0)); } }
process.exit(bad);
