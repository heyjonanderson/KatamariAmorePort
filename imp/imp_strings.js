// KImp_strings — port of export_strings.py
// Reads <Language>.lproj/STRING.dat for six languages and writes one JSON file per language:
//   {names: [[group name, first string index], ...], strings: [...]}

function _latin1(u8, start, end) {
  let s = '';
  const n = Math.min(end, u8.length);
  for (let i = start; i < n; i++) s += String.fromCharCode(u8[i]);
  return s;
}

function _rstrip(s) {
  // Python .rstrip(' \x00')
  return s.replace(/[ \x00]+$/, '');
}

function _strip(s) {
  // Python .strip() — whitespace at both ends (incl. latin1 0x85/0xa0 and py file separators)
  return s.replace(/^[\s\x1c-\x1f]+/, '').replace(/[\s\x1c-\x1f]+$/, '');
}

function _parseDat(d) {
  const u8 = (d instanceof Uint8Array) ? d : new Uint8Array(d);
  const dv = new DataView(u8.buffer, u8.byteOffset, u8.byteLength);
  const tsize = (u8.length >= 4) ? dv.getUint32(0) : 0;
  const count = (u8.length > 4) ? u8[4] : 0;
  const base = 4 + tsize;
  const ents = [];
  for (let i = 0; i < count; i++) {
    const o = 5 + i * 13;
    const t = u8[o];
    const name = _rstrip(_latin1(u8, o + 1, o + 9));
    const off = dv.getUint32(o + 9);
    ents.push([t, name, off]);
  }
  for (let i = 0; i < ents.length; i++) {
    const end = (i + 1 < ents.length) ? ents[i + 1][2] : (u8.length - base);
    ents[i].push(end - ents[i][2]);
  }
  return { d: u8, base: base, ents: ents };
}

function _exportStrings(u8, base, ents) {
  const x = ents[0];
  // Python: c = d[b + x[2] + 4 : b + x[2] + x[3]]  (payload without the 4 byte length prefix)
  const c = u8.subarray(base + x[2] + 4, base + x[2] + x[3]);
  const dv = new DataView(c.buffer, c.byteOffset, c.byteLength);

  const n = (c.length >= 4) ? dv.getUint32(0) : 0;
  const names = [];
  for (let i = 0; i < n; i++) {
    const nm = _strip(_latin1(c, 4 + i * 20, 20 + i * 20));
    const idx = dv.getUint32(20 + i * 20);
    names.push([nm, idx]);
  }

  const p = 4 + n * 20;
  const cnt = (c.length >= p + 4) ? dv.getUint32(p) : 0;
  const pool = p + 4 + cnt * 8;
  const td = new TextDecoder('utf-8');
  const strings = [];
  for (let k = 0; k < cnt; k++) {
    const o = dv.getUint32(p + 4 + k * 8);
    const l = dv.getUint32(p + 8 + k * 8);
    strings.push(td.decode(c.subarray(pool + o, pool + o + l)));
  }

  return { names: names, strings: strings };
}

async function build(app, K, ctx) {
  const langs = [
    ['English', 'en'],
    ['French', 'fr'],
    ['German', 'de'],
    ['Italian', 'it'],
    ['Japanese', 'ja'],
    ['Spanish', 'es']
  ];

  let listing = [];
  try {
    const l = app.list();
    if (l) listing = l;
  } catch (e) { listing = []; }

  const byLower = new Map();
  for (let i = 0; i < listing.length; i++) {
    const nm = String(listing[i]);
    const key = nm.toLowerCase();
    if (!byLower.has(key)) byLower.set(key, nm);
  }

  function resolve(name) {
    for (let i = 0; i < listing.length; i++) {
      if (listing[i] === name) return name;
    }
    const key = name.toLowerCase();
    if (byLower.has(key)) return byLower.get(key);
    return name;
  }

  const files = {};
  for (let i = 0; i < langs.length; i++) {
    const folder = langs[i][0];
    const code = langs[i][1];
    const src = resolve(folder + '.lproj/STRING.dat');
    let obj = { names: [], strings: [] };
    try {
      const d = await app.read(src);
      const parsed = _parseDat(d);
      if (parsed.ents.length > 0) {
        obj = _exportStrings(parsed.d, parsed.base, parsed.ents);
      }
    } catch (e) {
      obj = { names: [], strings: [] };
    }
    files['data/strings_' + code + '.json'] = JSON.stringify(obj);
  }
  return files;
}

const api = { build };
(typeof window !== 'undefined' ? window : globalThis).KImp_strings = api;
if (typeof module !== 'undefined' && module.exports) module.exports = api;
