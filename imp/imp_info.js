// KImp_info: writes data/<stage>/info_<code>.json : { monolist name : Collection text }  (same layout as imp_names.js, chunk MONOIN<nn>)
'use strict';

// ---- helpers ------------------------------------------------------------------------

function latin1Slice(u8, start, end) {
  if (start < 0) start = 0;
  if (end > u8.length) end = u8.length;
  let s = '';
  for (let i = start; i < end; i++) s += String.fromCharCode(u8[i]);
  return s;
}

// Python str.rstrip() / .strip() whitespace classes (latin1 range + common unicode spaces)
const WS_TAIL = /[\x09-\x0d\x20\x85\xa0\u1680\u2000-\u200a\u2028\u2029\u202f\u205f\u3000]+$/;
const WS_BOTH = /^[\x09-\x0d\x20\x85\xa0\u1680\u2000-\u200a\u2028\u2029\u202f\u205f\u3000]+|[\x09-\x0d\x20\x85\xa0\u1680\u2000-\u200a\u2028\u2029\u202f\u205f\u3000]+$/g;

function pyRstrip(s) { return s.replace(WS_TAIL, ''); }
function pyStrip(s) { return s.replace(WS_BOTH, ''); }

// ---- tables.py : parse_monolist -------------------------------------------------------
// record: u32 id, 16 byte name, 1 pad byte, 8 byte model, 3 big endian floats, 1 cat byte,
//         shift_jis desc terminated by the first NUL byte (we only need to walk past it).
function parseMonolist(c) {
  const dv = new DataView(c.buffer, c.byteOffset, c.byteLength);
  const n = dv.getUint32(0);
  let o = 4;
  const out = [];
  for (let i = 0; i < n; i++) {
    const rid = dv.getUint32(o); o += 4;
    const name = pyRstrip(latin1Slice(c, o, o + 16)); o += 16;
    o += 1;
    const model = pyRstrip(latin1Slice(c, o, o + 8)); o += 8;
    const f = [dv.getFloat32(o), dv.getFloat32(o + 4), dv.getFloat32(o + 8)]; o += 12;
    const cat = c[o]; o += 1;
    // desc: shift_jis, ends at the first NUL byte (trail bytes are never 0x00, so a byte scan is exact)
    let e = o;
    while (e < c.length && c[e] !== 0) e++;
    o = e;
    out.push({ id: rid, name: name, model: model, f: f, cat: cat });
  }
  return out;
}

// ---- exporter ------------------------------------------------------------------------

const LANGS = [
  ['en', 'English'],
  ['fr', 'French'],
  ['de', 'German'],
  ['it', 'Italian'],
  ['es', 'Spanish'],
  ['ja', 'Japanese']
];

const STAGE_RE = /^S(\d{3})MLST\.dat$/;

function findFile(list, wanted) {
  for (let i = 0; i < list.length; i++) if (list[i] === wanted) return wanted;
  for (let i = 0; i < list.length; i++) {
    const n = list[i];
    if (n.length >= wanted.length && n.slice(n.length - wanted.length) === wanted &&
        (n.length === wanted.length || n[n.length - wanted.length - 1] === '/')) return n;
  }
  return null;
}

function firstChunk(chunks, name) {
  for (let i = 0; i < chunks.length; i++) if (chunks[i].name === name) return chunks[i];
  return null;
}

async function build(app, K, ctx) {
  const files = {};
  const list = app.list() || [];
  const cache = new Map();
  async function read(name) {
    if (!cache.has(name)) cache.set(name, Promise.resolve(app.read(name)));
    return cache.get(name);
  }

  // stages: every S###MLST.dat present, sorted by stage id
  const stages = [];
  for (let i = 0; i < list.length; i++) {
    const full = list[i];
    const base = full.slice(full.lastIndexOf('/') + 1);
    const m = STAGE_RE.exec(base);
    if (m) stages.push({ id: 'S' + m[1], num: parseInt(m[1], 10), file: full });
  }
  stages.sort(function (a, b) { return a.id < b.id ? -1 : (a.id > b.id ? 1 : 0); });

  const td = new TextDecoder('utf-8'); // non-fatal: invalid bytes become U+FFFD, like 'replace'

  for (let s = 0; s < stages.length; s++) {
    const st = stages[s];

    // MONOLIST of the stage
    let mons = [];
    const d = await read(st.file);
    const chunks = K.datParse(d);
    const mono = firstChunk(chunks, 'MONOLIST');
    if (mono) mons = parseMonolist(mono.payload);

    for (let l = 0; l < LANGS.length; l++) {
      const code = LANGS[l][0];
      const folder = LANGS[l][1];

      // MONONA<nn> chunk of <Folder>.lproj/MONONAME.dat, where nn is the stage number minus one
      let names = [];
      const monoNameFile = findFile(list, folder + '.lproj/MONONAME.dat');
      if (monoNameFile) {
        const nd = await read(monoNameFile);
        const nch = firstChunk(K.datParse(nd), 'MONOIN' + String(st.num - 1).padStart(2, '0'));
        if (nch) {
          const p = nch.payload;
          const dv = new DataView(p.buffer, p.byteOffset, p.byteLength);
          const cnt = dv.getUint32(4);
          const pool = 8 + 8 * cnt;
          for (let k = 0; k < cnt; k++) {
            const off_ = dv.getUint32(8 + 8 * k);
            const ln_ = dv.getUint32(12 + 8 * k);
            let str = td.decode(p.subarray(pool + off_, pool + off_ + ln_));
            str = str.split('\x00').join('');
            names.push(pyStrip(str));
          }
        }
      }

      const out = {};
      for (let i = 0; i < mons.length; i++) {
        if (i < names.length && names[i]) out[mons[i].name] = names[i];
      }
      files['data/' + st.id + '/info_' + code + '.json'] = JSON.stringify(out);
    }
  }

  return files;
}

const api = { build };
(typeof window !== 'undefined' ? window : globalThis).KImp_info = api;
if (typeof module !== 'undefined' && module.exports) module.exports = api;
