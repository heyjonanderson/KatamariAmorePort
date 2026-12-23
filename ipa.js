// IPA importer, step 1 (docs/NATIVE_PLAN.md): the JavaScript twin of tools/dat.py, tools/img.py and the image part of tools/dump_tex.py.
// Reads an IPA (a zip) or an unzipped app folder, parses the .dat containers (SPEC.md) and decodes the game's own palette images to PNG.
// Works in Node and in the browser (zip entries are inflated with DecompressionStream, PNGs deflated with CompressionStream).
// Not done yet (step 2): models and stage tables (tools/export.py, export_play.py), strings, audio. intro.json is read from the executable by imp_intro.js; kparam.json is only a reference (sim.js has the values inline).
(function (root) {
  'use strict';
  const NODE = typeof process !== 'undefined' && process.versions && process.versions.node && typeof require === 'function';
  const zlib = NODE ? require('zlib') : null;

  async function pipe(u8, ctor, fmt) {
    const s = new Blob([u8]).stream().pipeThrough(new ctor(fmt)), r = s.getReader(), parts = []; let n = 0;
    for (;;) { const { done, value } = await r.read(); if (done) break; parts.push(value); n += value.length; }
    const out = new Uint8Array(n); let o = 0; for (const p of parts) { out.set(p, o); o += p.length; } return out;
  }
  const inflateRaw = async u8 => zlib ? new Uint8Array(zlib.inflateRawSync(u8)) : pipe(u8, DecompressionStream, 'deflate-raw');
  const deflate = async u8 => zlib ? new Uint8Array(zlib.deflateSync(u8, { level: 6 })) : pipe(u8, CompressionStream, 'deflate');

  // ---- zip: central directory, stored and deflated entries
  function zipOpen(u8) {
    const dv = new DataView(u8.buffer, u8.byteOffset, u8.byteLength); let e = u8.length - 22;
    while (e >= 0 && dv.getUint32(e, true) !== 0x06054b50) e--;
    if (e < 0) throw new Error('not a zip');
    const count = dv.getUint16(e + 10, true); let p = dv.getUint32(e + 16, true); const ents = new Map(), td = new TextDecoder();
    for (let i = 0; i < count; i++) {
      if (dv.getUint32(p, true) !== 0x02014b50) throw new Error('bad zip directory');
      const method = dv.getUint16(p + 10, true), csize = dv.getUint32(p + 20, true), size = dv.getUint32(p + 24, true), nl = dv.getUint16(p + 28, true), xl = dv.getUint16(p + 30, true), cl = dv.getUint16(p + 32, true), off = dv.getUint32(p + 42, true);
      ents.set(td.decode(u8.subarray(p + 46, p + 46 + nl)), { method, csize, size, off }); p += 46 + nl + xl + cl;
    }
    return {
      names: () => [...ents.keys()], has: n => ents.has(n),
      async read(n) {
        const z = ents.get(n); if (!z) throw new Error('not in zip: ' + n);
        const lh = z.off, start = lh + 30 + dv.getUint16(lh + 26, true) + dv.getUint16(lh + 28, true), raw = u8.subarray(start, start + z.csize);
        if (z.method === 0) return raw.slice(); if (z.method !== 8) throw new Error('zip method ' + z.method);
        return inflateRaw(raw);
      },
    };
  }

  // ---- .dat container (SPEC.md): u32 table size, u8 count, count x (u8 type, 8 char name, u32 offset), data from 4 + table size, every chunk starts with u32 length
  function datParse(u8) {
    const dv = new DataView(u8.buffer, u8.byteOffset, u8.byteLength), tsize = dv.getUint32(0), count = u8[4], base = 4 + tsize, ents = [];
    if (tsize !== 1 + 13 * count) throw new Error('bad .dat table');
    for (let i = 0; i < count; i++) { const o = 5 + i * 13; let name = ''; for (let k = 1; k <= 8; k++) name += String.fromCharCode(u8[o + k]); ents.push({ type: u8[o], name: name.replace(/[ \0]+$/, ''), off: dv.getUint32(o + 9) }); }
    for (let i = 0; i < ents.length; i++) { const end = i + 1 < ents.length ? ents[i + 1].off : u8.length - base; ents[i].size = end - ents[i].off; ents[i].payload = u8.subarray(base + ents[i].off + 4, base + ents[i].off + ents[i].size); }   // payload = the chunk without its length word
    return ents;
  }

  // ---- image chunk (SPEC.md): byte1 flags (1 alpha, 8 eight bit indices, 0x10 direct colour), u16 palette count, u16 w, u16 h, data. 4 bit: high nibble first
  function imageDecode(pl) {
    const dv = new DataView(pl.buffer, pl.byteOffset, pl.byteLength), flags = pl[1], cnt = dv.getUint16(2), w = dv.getUint16(4), h = dv.getUint16(6), alpha = flags & 1, idx8 = !!(flags & 8), direct = !!(flags & 0x10), out = new Uint8Array(w * h * 4);
    let p = 8;
    if (direct) { const bpp = alpha ? 4 : 3; for (let i = 0; i < w * h; i++) { out[i * 4] = pl[p]; out[i * 4 + 1] = pl[p + 1]; out[i * 4 + 2] = pl[p + 2]; out[i * 4 + 3] = alpha ? pl[p + 3] : 255; p += bpp; } return { w, h, rgba: out }; }
    const n = cnt || 256, ps = alpha ? 4 : 3, pal = new Uint8Array(256 * 4); for (let i = 0; i < n; i++) { pal[i * 4] = pl[p]; pal[i * 4 + 1] = pl[p + 1]; pal[i * 4 + 2] = pl[p + 2]; pal[i * 4 + 3] = alpha ? pl[p + 3] : 255; p += ps; }
    for (let i = 0; i < w * h; i++) { const ix = idx8 ? pl[p + i] : (i & 1 ? pl[p + (i >> 1)] & 15 : pl[p + (i >> 1)] >> 4); out[i * 4] = pal[ix * 4]; out[i * 4 + 1] = pal[ix * 4 + 1]; out[i * 4 + 2] = pal[ix * 4 + 2]; out[i * 4 + 3] = pal[ix * 4 + 3]; }
    return { w, h, rgba: out };
  }

  // ---- PNG writer (RGBA 8 bit, filter 0)
  const CRC = (() => { const t = new Uint32Array(256); for (let n = 0; n < 256; n++) { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; t[n] = c >>> 0; } return t; })();
  const crc32 = u8 => { let c = 0xffffffff; for (let i = 0; i < u8.length; i++) c = CRC[(c ^ u8[i]) & 255] ^ (c >>> 8); return (c ^ 0xffffffff) >>> 0; };
  async function pngEncode(w, h, rgba) {
    const raw = new Uint8Array(h * (w * 4 + 1)); for (let y = 0; y < h; y++) raw.set(rgba.subarray(y * w * 4, (y + 1) * w * 4), y * (w * 4 + 1) + 1);
    const idat = await deflate(raw), chunks = [], chunk = (type, data) => { const b = new Uint8Array(12 + data.length), dv = new DataView(b.buffer); dv.setUint32(0, data.length); for (let i = 0; i < 4; i++) b[4 + i] = type.charCodeAt(i); b.set(data, 8); dv.setUint32(8 + data.length, crc32(b.subarray(4, 8 + data.length))); chunks.push(b); };
    const ih = new Uint8Array(13), iv = new DataView(ih.buffer); iv.setUint32(0, w); iv.setUint32(4, h); ih[8] = 8; ih[9] = 6;
    chunk('IHDR', ih); chunk('IDAT', idat); chunk('IEND', new Uint8Array(0));
    const sig = [137, 80, 78, 71, 13, 10, 26, 10], total = 8 + chunks.reduce((a, c) => a + c.length, 0), out = new Uint8Array(total); out.set(sig, 0); let o = 8; for (const c of chunks) { out.set(c, o); o += c.length; } return out;
  }

  // The app files by name, from a zip (the IPA, "Payload/<x>.app/<name>") or from a function. Returns { list(), read(name) } over the files in the app folder
  function appFromZip(u8) {
    const z = zipOpen(u8), pre = z.names().map(n => /^(Payload\/[^/]+\.app\/)/.exec(n)).find(Boolean); if (!pre) throw new Error('no Payload/*.app in the zip');
    return { list: () => z.names().filter(n => n.startsWith(pre[1]) && !n.endsWith('/')).map(n => n.slice(pre[1].length)), read: n => z.read(pre[1] + n) };
  }
  // The same from a File or Blob, reading only the parts that are needed (an IPA is 200 MB: a phone should not hold it all)
  async function appFromBlob(blob) {
    const rd = async (a, b) => new Uint8Array(await blob.slice(a, b).arrayBuffer()), n = blob.size, tail = await rd(Math.max(0, n - 65600), n), tv = new DataView(tail.buffer); let e = tail.length - 22;
    while (e >= 0 && tv.getUint32(e, true) !== 0x06054b50) e--; if (e < 0) throw new Error('not a zip');
    const count = tv.getUint16(e + 10, true), dlen = tv.getUint32(e + 12, true), doff = tv.getUint32(e + 16, true), dir = await rd(doff, doff + dlen), dv = new DataView(dir.buffer), td = new TextDecoder(), ents = new Map(); let p = 0;
    for (let i = 0; i < count; i++) {
      if (dv.getUint32(p, true) !== 0x02014b50) throw new Error('bad zip directory');
      const nl = dv.getUint16(p + 28, true); ents.set(td.decode(dir.subarray(p + 46, p + 46 + nl)), { method: dv.getUint16(p + 10, true), csize: dv.getUint32(p + 20, true), off: dv.getUint32(p + 42, true) }); p += 46 + nl + dv.getUint16(p + 30, true) + dv.getUint16(p + 32, true);
    }
    const pre = [...ents.keys()].map(k => /^(Payload\/[^/]+\.app\/)/.exec(k)).find(Boolean); if (!pre) throw new Error('no Payload/*.app in the zip');
    return {
      list: () => [...ents.keys()].filter(k => k.startsWith(pre[1]) && !k.endsWith('/')).map(k => k.slice(pre[1].length)),
      async read(k) {
        const z = ents.get(pre[1] + k); if (!z) throw new Error('not in zip: ' + k); const h = await rd(z.off, z.off + 30), hv = new DataView(h.buffer), s = z.off + 30 + hv.getUint16(26, true) + hv.getUint16(28, true), raw = await rd(s, s + z.csize);
        if (z.method === 0) return raw; if (z.method !== 8) throw new Error('zip method ' + z.method); return inflateRaw(raw);
      },
    };
  }
  // Every type 1 chunk of the given .dat files (default: all) as { 'tex/<dat stem>/<chunk>.png': bytes }, like tools/dump_tex.py. onFile(name) for progress
  async function decodeImages(app, only, onFile) {
    const out = {}, files = app.list().filter(n => /\.dat$/.test(n) && !n.includes('/') && (!only || only.includes(n.slice(0, -4))));
    for (const f of files) { onFile && onFile(f); const stem = f.slice(0, -4); for (const c of datParse(await app.read(f))) if (c.type === 1) { const im = imageDecode(c.payload); out['tex/' + stem + '/' + c.name + '.png'] = await pngEncode(im.w, im.h, im.rgba); } }
    return out;
  }

  const api = { zipOpen, datParse, imageDecode, pngEncode, appFromZip, appFromBlob, decodeImages, crc32 };
  root.KIpa = api; if (typeof module !== 'undefined' && module.exports) module.exports = api;
})(typeof window !== 'undefined' ? window : globalThis);
