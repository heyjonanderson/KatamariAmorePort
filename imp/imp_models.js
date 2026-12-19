function latin1Range(u8, a, b) {
  let s = '';
  for (let i = a; i < b; i++) s += String.fromCharCode(u8[i]);
  return s;
}

function rstripSpaceNul(s) {
  let e = s.length;
  while (e > 0) {
    const ch = s.charCodeAt(e - 1);
    if (ch === 0x20 || ch === 0x00) e--; else break;
  }
  return s.slice(0, e);
}

function stripWs(s) {
  return s.replace(/^\s+/, '').replace(/\s+$/, '');
}

function mdlParse(c) {
  const dv = new DataView(c.buffer, c.byteOffset, c.byteLength);
  let o = 0;
  function u16() {
    if (o + 2 > c.length) throw new Error('eof u16 @' + o);
    const v = dv.getUint16(o); o += 2; return v;
  }
  function fl(n) {
    if (o + 4 * n > c.length) throw new Error('eof floats @' + o + ' need ' + n);
    const arr = new Array(n);
    for (let i = 0; i < n; i++) { arr[i] = dv.getFloat32(o); o += 4; }
    return arr;
  }
  const m = {};
  m.flags = u16();
  m.bbox = (m.flags & 0x10) ? fl(6) : null;
  const n = u16();
  const p = fl(n * 3);
  m.pos = [];
  for (let i = 0; i < n; i++) m.pos.push([p[i * 3], p[i * 3 + 1], p[i * 3 + 2]]);
  const n2 = u16();
  const q = fl(n2 * 3);
  m.nrm = [];
  for (let i = 0; i < n2; i++) m.nrm.push([q[i * 3], q[i * 3 + 1], q[i * 3 + 2]]);
  const n3 = u16();
  m.ncol = n3;
  if (n3) {
    if (o + 4 * n3 > c.length) throw new Error('eof col');
    o += 4 * n3;
  }
  const n4 = u16();
  const r = fl(n4 * 2);
  m.uv = [];
  for (let i = 0; i < n4; i++) m.uv.push([r[i * 2], r[i * 2 + 1]]);
  const ns = u16();
  m.subs = [];
  for (let i = 0; i < ns; i++) {
    if (o + 3 + 8 > c.length) throw new Error('eof sub hdr');
    o += 3; // pre
    const name = rstripSpaceNul(latin1Range(c, o, o + 8));
    o += 8;
    const nt = u16();
    if (o + nt * 6 > c.length) throw new Error('eof idx @' + o + ' nt=' + nt);
    const tris = new Array(nt * 3);
    for (let k = 0; k < nt * 3; k++) { tris[k] = dv.getUint16(o); o += 2; }
    m.subs.push({ tex: name, tris: tris });
  }
  m.trail = c.length - o;
  return m;
}

function mapLocNames(c) {
  const dv = new DataView(c.buffer, c.byteOffset, c.byteLength);
  const n = dv.getUint16(0);
  const out = [];
  for (let k = 0; k < n; k++) out.push(stripWs(latin1Range(c, 2 + 8 * k, 10 + 8 * k)));
  return out;
}

function modelsOf(K, u8, fn) {
  const chunks = K.datParse(u8);
  let keep = null;
  if (fn.endsWith('MAPM.dat')) {
    const loc = chunks.filter(e => e.name === 'MAP_LOC');
    /* the checked-in data keeps every model of the file (extra ones are never placed, A22); tools/export.py filters them, so the pack differs from data/ only by those unused models */
  }
  const out = [];
  for (const e of chunks) {
    const name = rstripSpaceNul(e.name || '');
    if (e.type === 2 && (keep === null || keep.has(name))) out.push([name, mdlParse(e.payload)]);
  }
  return out;
}

function exportGroup(models, texdirs, tex, tag) {
  const parts = [];
  let len = 0;
  const man = [];
  const used = new Set();
  for (const [name, m] of models) {
    const nv = m.pos.length;
    const voff = len;
    const vb = new Uint8Array(nv * 32);
    const dv = new DataView(vb.buffer);
    for (let i = 0; i < nv; i++) {
      const p = m.pos[i];
      const nr = m.nrm[i];
      const uv = m.uv[i];
      const o = i * 32;
      dv.setFloat32(o, p[0], true);
      dv.setFloat32(o + 4, p[1], true);
      dv.setFloat32(o + 8, p[2], true);
      dv.setFloat32(o + 12, nr[0], true);
      dv.setFloat32(o + 16, nr[1], true);
      dv.setFloat32(o + 20, nr[2], true);
      dv.setFloat32(o + 24, uv[0], true);
      dv.setFloat32(o + 28, uv[1], true);
    }
    parts.push(vb); len += vb.length;
    const subs = [];
    for (const s of m.subs) {
      const ioff = len;
      const ib = new Uint8Array(s.tris.length * 2);
      const dv2 = new DataView(ib.buffer);
      for (let i = 0; i < s.tris.length; i++) dv2.setUint16(i * 2, s.tris[i], true);
      parts.push(ib); len += ib.length;
      subs.push({ tex: s.tex, off: ioff, n: s.tris.length });
      used.add(s.tex);
    }
    while (len % 4) { parts.push(new Uint8Array(1)); len++; }
    man.push({ name: name, voff: voff, nv: nv, subs: subs, bbox: m.bbox });
  }
  const bin = new Uint8Array(len);
  let off = 0;
  for (const p of parts) { bin.set(p, off); off += p.length; }
  const texFiles = {};
  const texList = [];
  const usedSorted = Array.from(used).sort();
  for (const tname of usedSorted) {
    let found = false;
    for (const td of texdirs) {
      const key = 'tex/' + td + '/' + tname + '.png';
      if (tex && tex[key]) { texFiles[tname] = tex[key]; found = true; break; }
    }
    if (found) texList.push(tname);
  }
  const json = JSON.stringify({ models: man, tex: texList });
  return { bin: bin, json: json, texFiles: texFiles };
}

async function build(app, K, ctx) {
  const files = {};
  const list = app.list();
  const have = new Set(list);
  const stageSet = new Set();
  for (const p of list) {
    if (p.indexOf('/') !== -1) continue;
    if (!/^S\d{3}.*\.dat$/.test(p)) continue;
    const m = /^(S\d{3})/.exec(p);
    if (m) stageSet.add(m[1]);
  }
  const stages = Array.from(stageSet).sort();
  files['data/stages.json'] = JSON.stringify(stages);
  for (const st of stages) {
    const mm = have.has(st + 'MAPM.dat') ? modelsOf(K, await app.read(st + 'MAPM.dat'), st + 'MAPM.dat') : [];
    const om = have.has(st + 'OBJM.dat') ? modelsOf(K, await app.read(st + 'OBJM.dat'), st + 'OBJM.dat') : [];
    const mapRes = exportGroup(mm, [st + 'MAPT', st + 'OBJT'], ctx.tex, 'map');
    const objRes = exportGroup(om, [st + 'OBJT', st + 'MAPT'], ctx.tex, 'obj');
    files['data/' + st + '/map.bin'] = mapRes.bin;
    files['data/' + st + '/map.json'] = mapRes.json;
    files['data/' + st + '/obj.bin'] = objRes.bin;
    files['data/' + st + '/obj.json'] = objRes.json;
    for (const name of Object.keys(mapRes.texFiles)) files['data/' + st + '/tex/' + name + '.png'] = mapRes.texFiles[name];
    for (const name of Object.keys(objRes.texFiles)) files['data/' + st + '/tex/' + name + '.png'] = objRes.texFiles[name];
  }
  return files;
}

const api = { build, exportGroup, mdlParse, mapLocNames };
(typeof window !== 'undefined' ? window : globalThis).KImp_models = api;
if (typeof module !== 'undefined' && module.exports) module.exports = api;

