// Camera wall swing bot (A112, A205). The engine swings the eye once (no second test). Candidate axes: A = straight up about the axis across the view (the port), B = about the fixed world axis (-1,0,0) in either sense.
// For every ball position on a grid and 24 headings where the wanted eye is behind a wall, the line from the ball to the swung eye is tested again: the share that is clear says which reading keeps the ball in view.
const { chromium } = require('playwright');
(async () => {
  const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] }); const out = [];
  for (const st of (process.argv[2] || 'S001,S002,S003,S005,S009,S011,S020').split(',')) {
    const p = await b.newPage({ viewport: { width: 600, height: 400 } }); const errs = []; p.on('pageerror', e => errs.push(e.message));
    await p.goto('http://localhost:8123/game.html?stage=' + st + '&mode=timeattack&nodemo=1'); await p.waitForFunction(() => typeof S !== 'undefined' && S && S.pos && S.camHit !== undefined, null, { timeout: 60000 });
    const r = await p.evaluate(() => {
      const c = G.cam, R = S.diam / 2, DEG = Math.PI / 180; let xs = S.objs.map(o => o.pos[0]), zs = S.objs.map(o => o.pos[2]);
      const x0 = Math.min(...xs) - 50, x1 = Math.max(...xs) + 50, z0 = Math.min(...zs) - 50, z1 = Math.max(...zs) + 50, stepX = (x1 - x0) / 40, stepZ = (z1 - z0) / 40;
      const res = { pos: 0, hits: 0, A: 0, Bp: 0, Bm: 0, Aflat: 0 };
      if (!S.camHit) return Object.assign(res, { none: true });
      for (let x = x0; x <= x1; x += stepX) for (let z = z0; z <= z1; z += stepZ) {
        const g = KSim.supportAt(S, x, z, 1e6, 1e6); if (g === null) continue; const py = g + R; res.pos++;
        for (let h = 0; h < 24; h++) {
          const yaw = h * Math.PI / 12, fx = Math.sin(yaw), fz = Math.cos(yaw);
          const ef = [x - fx * c.back, py + c.up, z - fz * c.back], tg = [x + fx * c.ahead, py + c.lookUp, z + fz * c.ahead];
          const rb = [ef[0] - x, ef[1] - py, ef[2] - z], lb = Math.hypot(...rb);
          const t = KSim.rayHit(S, x, py, z, rb[0] / lb, rb[1] / lb, rb[2] / lb, lb, true); if (t === null) continue; res.hits++;
          const d0 = [ef[0] - tg[0], ef[1] - tg[1], ef[2] - tg[2]], len0 = Math.hypot(...d0), hz = Math.hypot(d0[0], d0[2]), e0 = Math.atan2(d0[1], hz);
          const f = t / lb, sw = Math.max(0, Math.min(10 + 75 * Math.min(1, Math.max(0, 1 - f)), 85 - e0 / DEG)) * DEG;
          const clear = eye => { if (eye[1] < 0.1) eye = [eye[0], 0.1, eye[2]]; const v = [eye[0] - x, eye[1] - py, eye[2] - z], l = Math.hypot(...v); return KSim.rayHit(S, x, py, z, v[0] / l, v[1] / l, v[2] / l, l, true) === null; };
          const e = e0 + sw; const eyeA = [tg[0] + d0[0] / hz * Math.cos(e) * len0, tg[1] + Math.sin(e) * len0, tg[2] + d0[2] / hz * Math.cos(e) * len0];
          const rotX = a => { const ca = Math.cos(a), sa = Math.sin(a); return [tg[0] + d0[0], tg[1] + d0[1] * ca - d0[2] * sa, tg[2] + d0[1] * sa + d0[2] * ca]; };   // rotation of eye - look about the world x axis
          if (clear(eyeA)) res.A++; if (clear(rotX(sw))) res.Bp++; if (clear(rotX(-sw))) res.Bm++;
        }
      }
      return res;
    });
    out.push([st, r]); console.log(st, JSON.stringify(r), r.hits ? 'clear after swing: A ' + (100 * r.A / r.hits).toFixed(1) + '%  B+ ' + (100 * r.Bp / r.hits).toFixed(1) + '%  B- ' + (100 * r.Bm / r.hits).toFixed(1) + '%' : ''); await p.close();
  }
  await b.close();
})();
