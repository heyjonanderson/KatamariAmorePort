// KImp_extra: the tables that sit in the game's executable: data/S007/maze.json (Pac-Man), data/S021/galaga.json (Galaga) and, through imp_intro.js, data/intro.json.
'use strict';
(function () {
  const need = () => (typeof module !== 'undefined' && module.exports ? require('../imp_intro.js') : globalThis.KImp_intro);
  async function build(app, K, ctx) {
    const intro = need(), M = await intro.executable(app), at = vm => { for (const s of M.segs) if (vm >= s.vm && vm < s.vm + s.fs) return M.base + s.fo + (vm - s.vm); throw new Error('address 0x' + vm.toString(16) + ' is outside the executable'); };
    const I = (vm, n) => { const o = at(vm), r = []; for (let i = 0; i < n; i++) r.push(M.dv.getInt32(o + 4 * i, true)); return r; };
    const F = (vm, n, k) => { const o = at(vm), r = [], m = Math.pow(10, k); for (let i = 0; i < n; i++) r.push(Math.round(M.dv.getFloat32(o + 4 * i, true) * m) / m); return r; };
    const rows = (a, w) => { const r = []; for (let i = 0; i < a.length; i += w) r.push(a.slice(i, i + w)); return r; };
    const maze = { src: 'executable: nodes at 0x786d0, edges at 0x89894', nodes: rows(F(0x786d0, 136, 3), 2), edges: rows(I(0x89894, 178), 2) };
    const galaga = { paths: rows(I(0x788f0, 416), 16), sin: I(0x78f70, 1024), entryOff: rows(F(0x8ad68, 60, 4), 4), diveOff: rows(F(0x8ae58, 16, 4), 4).concat([[0, 0, 0, 0], [0, 0, 0, 0]]), rows: rows(rows(I(0x89e68, 960), 8), 40), t89e20: I(0x89e20, 12), t89e28: I(0x89e28, 16) };
    return Object.assign({ 'data/S007/maze.json': JSON.stringify(maze), 'data/S021/galaga.json': JSON.stringify(galaga) }, await intro.build(app));
  }
  const api = { build };
  (typeof window !== 'undefined' ? window : globalThis).KImp_extra = api;
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
})();
