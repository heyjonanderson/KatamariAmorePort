// Importer module: data/intro.json read straight from the game's executable (replaces the Ghidra dump, tools/export_intro.ghidra.py).
// The three opening-story script tables and their sprite name lists sit in the executable's data segment at fixed addresses (A107).
// Works on the v1.3.2 armv7 binary. An App Store build has an encrypted executable (cryptid 1): we say so instead of reading noise.
(function (root) {
  'use strict';
  const PACKS = { 1: [0x8ae98, 0x8c6b0], 2: [0x8cc70, 0x8dfe4], 3: [0x8e5a4, 0x90188] };
  const TEXTS = { 1: 16, 2: 18, 3: 16 };
  function slice(u8) {
    const dv = new DataView(u8.buffer, u8.byteOffset, u8.byteLength); let base = 0;
    const m = dv.getUint32(0, false);
    if (m === 0xcafebabe) {                       // fat file: take the first armv7 (cpu type 12) slice
      const n = dv.getUint32(4, false); base = -1;
      for (let i = 0; i < n; i++) { const o = 8 + 20 * i; if (dv.getUint32(o, false) === 12) { base = dv.getUint32(o + 8, false); break; } }
      if (base < 0) throw new Error('no armv7 slice in the executable');
    } else if (dv.getUint32(0, true) !== 0xfeedface) throw new Error('executable is not a Mach-O file');
    const nc = dv.getUint32(base + 16, true); let p = base + 28; const segs = []; let crypt = 0;
    for (let i = 0; i < nc; i++) {
      const cmd = dv.getUint32(p, true), sz = dv.getUint32(p + 4, true);
      if (cmd === 1) segs.push({ vm: dv.getUint32(p + 24, true), vs: dv.getUint32(p + 28, true), fo: dv.getUint32(p + 32, true), fs: dv.getUint32(p + 36, true) });
      if (cmd === 0x21) crypt = dv.getUint32(p + 16, true);
      p += sz;
    }
    return { dv, base, segs, crypt, u8 };
  }
  // the first file without an extension that is a Mach-O file, with its segments; throws for an encrypted one
  async function executable(app) {
      let M = null;
      for (const n of app.list().filter(n => !n.includes('/') && !/\./.test(n))) {   // the executable has no extension: the first one that is a Mach-O file
        const u8 = await app.read(n), m = u8.length > 8 ? new DataView(u8.buffer, u8.byteOffset, 4).getUint32(0, false) : 0;
        if (m === 0xcafebabe || m === 0xcefaedfe) { M = slice(u8); break; }
      }
      if (!M) throw new Error('executable not found in the app folder');
      if (M.crypt) throw new Error('the executable is encrypted (App Store build). Use a decrypted IPA.');
      return M;
  }
  function build(app) {
    return (async () => {
      const M = await executable(app);
      const at = vm => { for (const s of M.segs) if (vm >= s.vm && vm < s.vm + s.fs) return M.base + s.fo + (vm - s.vm); throw new Error('address 0x' + vm.toString(16) + ' is outside the file'); };
      const W = vm => M.dv.getUint32(at(vm), true), F = vm => M.dv.getFloat32(at(vm), true), S = vm => M.dv.getInt32(at(vm), true);
      // Python round(): half to even on exact ties
      const rn = (x, k) => { const m = Math.pow(10, k), y = x * m, f = Math.floor(y); let r = y - f === 0.5 ? (f % 2 === 0 ? f : f + 1) : Math.round(y); return r / m; };
      const r3 = x => rn(x, 3), r4 = x => rn(x, 4), out = {};
      for (const p of [1, 2, 3]) {
        const [tb, nl] = PACKS[p], rows = [], sprites = [];
        for (let a = tb; ; a += 60) {
          const op = W(a); if (op === 0 || op > 0x1e || rows.length > 600) break;
          rows.push([op, S(a + 4), S(a + 8), r3(F(a + 12)), r3(F(a + 16)), S(a + 20), S(a + 24), S(a + 28), S(a + 32), W(a + 36), W(a + 40), W(a + 44), S(a + 48), r4(F(a + 52))]);
        }
        for (let a = nl; sprites.length < 200; a += 32) {
          let name = ''; for (let i = 0; i < 8; i++) { const c = M.u8[at(a + i)]; if (!c) break; name += String.fromCharCode(c); }
          if (name.length < 3 || !/^[\x21-\x7e]+$/.test(name) || !name.startsWith('Dem')) break;
          const w0 = W(a + 8), w1 = W(a + 12);
          sprites.push([name, w0 >>> 16, w1 & 0xffff, w1 >>> 16, W(a + 16)]);
        }
        out[p] = { sprites, rows, texts: TEXTS[p] };
      }
      return { 'data/intro.json': JSON.stringify(out) };
    })();
  }
  const api = { build, executable };
  root.KImp_intro = api; if (typeof module !== 'undefined' && module.exports) module.exports = api;
})(typeof window !== 'undefined' ? window : globalThis);
