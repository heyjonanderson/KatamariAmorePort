class Bad extends Error {}

function latin1(u8, a, b) {
  let s = '';
  for (let i = a; i < b; i++) s += String.fromCharCode(u8[i]);
  return s;
}

function rstripName(s) {
  let e = s.length;
  while (e > 0) {
    const c = s.charCodeAt(e - 1);
    if (c === 0x20 || c === 0x00) e--; else break;
  }
  return s.slice(0, e);
}

function hexOf(u8) {
  let s = '';
  for (let i = 0; i < u8.length; i++) {
    const v = u8[i] & 0xff;
    s += (v < 16 ? '0' : '') + v.toString(16);
  }
  return s;
}

/* port of mdl.parse : c = chunk payload after the 4-byte length prefix */
function mdlParse(c) {
  const len = c.length;
  let o = 0;

  function u16() {
    if (o + 2 > len) throw new Bad('eof u16 @' + o);
    const v = ((c[o] << 8) | c[o + 1]) & 0xffff;
    o += 2;
    return v;
  }
  function fl(n) {
    if (o + 4 * n > len) throw new Bad('eof floats @' + o + ' need ' + n);
    const out = new Array(n);
    if (n > 0) {
      const dv = new DataView(c.buffer, c.byteOffset + o, 4 * n);
      for (let i = 0; i < n; i++) out[i] = dv.getFloat32(i * 4);
    }
    o += 4 * n;
    return out;
  }

  const m = {};
  m.flags = u16();
  m.bbox = (m.flags & 0x10) ? fl(6) : null;

  let n = u16();
  const p = fl(n * 3);
  m.pos = [];
  for (let i = 0; i < n; i++) m.pos.push([p[i * 3], p[i * 3 + 1], p[i * 3 + 2]]);

  let n2 = u16();
  const q = fl(n2 * 3);
  m.nrm = [];
  for (let i = 0; i < n2; i++) m.nrm.push([q[i * 3], q[i * 3 + 1], q[i * 3 + 2]]);

  let n3 = u16();
  m.ncol = n3;
  if (n3) {
    if (o + 4 * n3 > len) throw new Bad('eof col');
    m.col = c.slice(o, o + 4 * n3);
    o += 4 * n3;
  } else {
    m.col = c.slice(o, o);
  }

  let n4 = u16();
  const r = fl(n4 * 2);
  m.uv = [];
  for (let i = 0; i < n4; i++) m.uv.push([r[i * 2], r[i * 2 + 1]]);

  const ns = u16();
  m.subs = [];
  for (let k = 0; k < ns; k++) {
    if (o + 3 + 8 > len) throw new Bad('eof sub hdr');
    const pre = c.slice(o, o + 3);
    o += 3;
    const name = rstripName(latin1(c, o, o + 8));
    o += 8;
    const nt = u16();
    if (o + nt * 6 > len) throw new Bad('eof idx @' + o + ' nt=' + nt);
    const tris = new Array(nt * 3);
    for (let i = 0; i < nt * 3; i++) tris[i] = ((c[o + i * 2] << 8) | c[o + i * 2 + 1]) & 0xffff;
    o += nt * 6;
    m.subs.push({ pre: hexOf(pre), tex: name, tris: tris });
  }
  m.trail = len - o;
  return m;
}

function texLookup(ctx, name) {
  if (!ctx) return null;
  const t = ctx.tex;
  if (!t) return null;
  const cands = ['tex/GAMEDATA/' + name + '.png', 'GAMEDATA/' + name + '.png', name + '.png'];
  for (let i = 0; i < cands.length; i++) {
    const k = cands[i];
    let v = null;
    if (typeof t.get === 'function') v = t.get(k);
    else if (typeof t === 'object') v = t[k];
    if (v !== undefined && v !== null) return v;
  }
  return null;
}

/* port of export.export_group */
function exportGroup(models, texdirs, tag, ctx, files) {
  const parts = [];
  let len = 0;
  const man = [];
  const used = [];
  const usedSet = new Set();

  for (let mi = 0; mi < models.length; mi++) {
    const name = models[mi][0];
    const m = models[mi][1];
    const nv = m.pos.length;

    const vb = new Uint8Array(nv * 32);
    const dv = new DataView(vb.buffer);
    for (let i = 0; i < nv; i++) {
      const p = m.pos[i];
      const nr = (m.nrm.length === nv) ? m.nrm[i] : ((m.nrm.length === 1) ? m.nrm[0] : null);
      const uv = (m.uv.length === nv) ? m.uv[i] : ((m.uv.length === 1) ? m.uv[0] : null);
      let b = i * 32;
      dv.setFloat32(b, p[0], true);
      dv.setFloat32(b + 4, p[1], true);
      dv.setFloat32(b + 8, p[2], true);
      if (nr) {
        dv.setFloat32(b + 12, nr[0], true);
        dv.setFloat32(b + 16, nr[1], true);
        dv.setFloat32(b + 20, nr[2], true);
      }
      if (uv) {
        dv.setFloat32(b + 24, uv[0], true);
        dv.setFloat32(b + 28, uv[1], true);
      }
    }
    const voff = len;
    parts.push(vb);
    len += vb.length;

    const subs = [];
    for (let si = 0; si < m.subs.length; si++) {
      const s = m.subs[si];
      const ioff = len;
      const ib = new Uint8Array(s.tris.length * 2);
      const idv = new DataView(ib.buffer);
      for (let i = 0; i < s.tris.length; i++) idv.setUint16(i * 2, s.tris[i] & 0xffff, true);
      parts.push(ib);
      len += ib.length;
      subs.push({ tex: s.tex, off: ioff, n: s.tris.length });
      if (!usedSet.has(s.tex)) { usedSet.add(s.tex); used.push(s.tex); }
    }

    while (len % 4) { parts.push(new Uint8Array(1)); len++; }

    man.push({ name: name, voff: voff, nv: nv, subs: subs, bbox: m.bbox });
  }

  const blob = new Uint8Array(len);
  let off = 0;
  for (let i = 0; i < parts.length; i++) { blob.set(parts[i], off); off += parts[i].length; }

  used.sort();
  const missing = [];
  const texOut = [];
  for (let i = 0; i < used.length; i++) {
    const tname = used[i];
    let found = null;
    for (let ti = 0; ti < texdirs.length; ti++) {
      const v = texLookup(ctx, tname);
      if (v !== null) { found = v; break; }
    }
    if (found !== null) {
      files['data/common/tex/' + tname + '.png'] = found;
      texOut.push(tname);
    } else {
      missing.push(tname);
    }
  }

  files['data/common/' + tag + '.bin'] = blob;
  files['data/common/' + tag + '.json'] = JSON.stringify({ models: man, tex: texOut });
  return { models: man.length, verts: man.reduce((a, x) => a + x.nv, 0), tex: texOut.length, missing: missing };
}

async function build(app, K, ctx) {
  const files = {};
  let list = [];
  try { list = app.list() || []; } catch (e) { list = []; }

  let gdName = null;
  for (let i = 0; i < list.length; i++) {
    const n = list[i];
    const b = n.slice(n.lastIndexOf('/') + 1);
    if (b === 'GAMEDATA.dat') { gdName = n; break; }
  }
  if (gdName === null) {
    for (let i = 0; i < list.length; i++) {
      const n = list[i];
      const b = n.slice(n.lastIndexOf('/') + 1);
      if (b.toLowerCase() === 'gamedata.dat') { gdName = n; break; }
    }
  }
  if (gdName === null) return files;

  const d = await app.read(gdName);
  const chunks = K.datParse(d) || [];

  const core = [];
  const ouji = [];
  for (let i = 0; i < chunks.length; i++) {
    const ch = chunks[i];
    if (!ch || ch.type !== 2) continue;
    const nm = rstripName(typeof ch.name === 'string' ? ch.name : '');
    if (nm.indexOf('GiCorM') === 0) core.push([nm, mdlParse(ch.payload)]);
    else if (nm.indexOf('GiOujiM') === 0) ouji.push([nm, mdlParse(ch.payload)]);
  }

  exportGroup(core, ['GAMEDATA'], 'core', ctx, files);
  exportGroup(ouji, ['GAMEDATA'], 'ouji', ctx, files);
  return files;
}

const api = { build };
(typeof window !== 'undefined' ? window : globalThis).KImp_core = api;
if (typeof module !== 'undefined' && module.exports) module.exports = api;
