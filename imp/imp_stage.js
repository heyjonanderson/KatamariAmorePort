// KImp_stage: writes data/<stage>/stage.json = {mono, mloc, hit}. Ported from tools/export_stage.py and tools/tables.py.
'use strict';
function latin1(u8, a, b) { let s = ''; if (b > u8.length) b = u8.length; for (let i = a; i < b; i++) s += String.fromCharCode(u8[i]); return s; }
const WS_TAIL = /[\x09-\x0d\x20\x85\xa0\u1680\u2000-\u200a\u2028\u2029\u202f\u205f\u3000]+$/;
const rstrip = s => s.replace(WS_TAIL, '');
// Python round(x, d): round half to even
function pyRound(x, d) { const m = Math.pow(10, d), y = x * m; let r = Math.round(y); if (Math.abs(y - Math.trunc(y)) === 0.5) r = 2 * Math.round(y / 2); return r / m; }
const r3 = x => pyRound(x, 3), r2 = x => pyRound(x, 2);
// Shift-JIS decode that keeps control bytes (< 0x20) as they are: the ICU based decoders in some runtimes swap 0x1a and 0x1c or drop them
function sjis(u8) {
  const td = new TextDecoder('shift_jis'); let out = '', a = 0;
  for (let i = 0; i <= u8.length; i++) {
    if (i === u8.length || u8[i] < 0x20) { if (i > a) out += td.decode(u8.subarray(a, i)); if (i < u8.length) out += String.fromCharCode(u8[i]); a = i + 1; }
  }
  return out;
}

function parseMonolist(c) {
  const dv = new DataView(c.buffer, c.byteOffset, c.byteLength);
  const n = dv.getUint32(0); let o = 4; const out = [];
  for (let i = 0; i < n; i++) {
    const id = dv.getUint32(o); o += 4;
    const name = rstrip(latin1(c, o, o + 16)); o += 16;
    o += 1;
    const model = rstrip(latin1(c, o, o + 8)); o += 8;
    const f = [dv.getFloat32(o), dv.getFloat32(o + 4), dv.getFloat32(o + 8)]; o += 12;
    const cat = c[o]; o += 1;
    let e = c.indexOf(0, o); if (e < 0) e = c.length;
    const desc = sjis(c.subarray(o, e)); o = e;
    out.push({ id, name, model, f, cat, desc });
  }
  return out;
}

function parseMloc(c) {
  const dv = new DataView(c.buffer, c.byteOffset, c.byteLength);
  const n = dv.getUint16(0); const names = [];
  for (let i = 0; i < n; i++) names.push(rstrip(latin1(c, 2 + 16 * i, 18 + 16 * i)));
  let o = 2 + 16 * n; const m = dv.getUint16(o); o += 2; const recs = [];
  for (let i = 0; i < m; i++) {
    const idx = dv.getUint16(o); const v = [];
    for (let k = 0; k < 6; k++) v.push(dv.getFloat32(o + 2 + 4 * k, true));
    o += 26;
    recs.push([names[idx], r3(v[0]), r3(v[1]), r3(v[2]), r3(v[3]), r3(v[4]), r3(v[5])]);
  }
  return recs;
}

function parseHitmap(h) {
  const dv = new DataView(h.buffer, h.byteOffset, h.byteLength);
  const nv = dv.getUint16(0); const v = [];
  for (let i = 0; i < nv * 3; i++) v.push(r2(dv.getFloat32(2 + 4 * i)));
  let o = 2 + nv * 12; o += 2; const polys = [];
  while (o < h.length) {
    const k = h[o], n = dv.getUint16(o + 1); const p = [k];
    for (let i = 0; i < n; i++) p.push(dv.getUint16(o + 3 + 2 * i));
    polys.push(p); o += 3 + 2 * n;
  }
  return { v, polys };
}

async function build(app, K, ctx) {
  const files = {}, list = app.list();
  const stages = list.filter(f => /^S\d{3}MLST\.dat$/.test(f)).map(f => f.slice(0, 4)).sort();
  const find = (chunks, name) => chunks.find(ch => ch.name === name) || null;
  for (const st of stages) {
    const ml = K.datParse(await app.read(st + 'MLST.dat'));
    const mono = parseMonolist(find(ml, 'MONOLIST').payload);
    const mloc = {};
    if (list.includes(st + 'MLOC.dat')) {
      for (const ch of K.datParse(await app.read(st + 'MLOC.dat'))) {
        if (ch.type === 4 && ch.name.startsWith('MP_') && ch.name !== 'MP_INF') mloc[ch.name] = parseMloc(ch.payload);
      }
    }
    let hit = null;
    if (list.includes(st + 'IBI.dat')) {
      const h = find(K.datParse(await app.read(st + 'IBI.dat')), 'HIT_MAP');
      if (h) hit = parseHitmap(h.payload);
    }
    files['data/' + st + '/stage.json'] = JSON.stringify({ mono, mloc, hit });
  }
  return files;
}
const api = { build, parseMonolist };
(typeof window !== 'undefined' ? window : globalThis).KImp_stage = api;
if (typeof module !== 'undefined' && module.exports) module.exports = api;
