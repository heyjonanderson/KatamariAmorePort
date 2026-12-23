// Data pack and the one data layer (docs/NATIVE_PLAN.md, step 1).
//
// KPack: a single file with an index and the data, looked up by name.
//   "KPK1", u32 count, u32 index byte length, then per entry: u16 name length, name (UTF-8), u32 offset (from the start of the data), u32 size
//   then the data. All numbers little endian. Names are paths like "data/S001/play.json" or "audio/bgm01.m4a".
// KData: the one place the game reads files from. A name found in the mounted pack comes from the pack, anything else falls back to fetch,
//   so the web port keeps working from its converted files. "?v=39" cache busters are ignored when looking in the pack.
//   Load a pack with ?kpk=<url> (?pack= is the stage pack 1 to 3) on any page, or KData.mount(await KPack.open(fileOrBuffer)) from code. KData.ready resolves when it is mounted.
// Works in the browser and in Node (tools/mkpack.js, tests/pack.js).
(function (root) {
  'use strict';
  const MAGIC = 0x314b504b;   // "KPK1"
  const te = new TextEncoder(), td = new TextDecoder();

  // entries: [{ name, data: Uint8Array | ArrayBuffer }]. Sorted by name so the same input gives the same bytes.
  function build(entries) {
    const list = entries.map(e => ({ name: e.name, nb: te.encode(e.name), data: e.data instanceof Uint8Array ? e.data : new Uint8Array(e.data) })).sort((a, b) => a.name < b.name ? -1 : a.name > b.name ? 1 : 0);
    for (let i = 1; i < list.length; i++) if (list[i].name === list[i - 1].name) throw new Error('duplicate name ' + list[i].name);
    let idx = 0; for (const e of list) { if (e.nb.length > 65535) throw new Error('name too long'); idx += 2 + e.nb.length + 8; }
    let total = 12 + idx, off = 0; for (const e of list) { e.off = off; off += e.data.length; } total += off;
    if (off > 0xffffffff) throw new Error('pack over 4 GB');
    const out = new Uint8Array(total), dv = new DataView(out.buffer); dv.setUint32(0, MAGIC, true); dv.setUint32(4, list.length, true); dv.setUint32(8, idx, true);
    let p = 12; for (const e of list) { dv.setUint16(p, e.nb.length, true); out.set(e.nb, p + 2); p += 2 + e.nb.length; dv.setUint32(p, e.off, true); dv.setUint32(p + 4, e.data.length, true); p += 8; }
    const base = 12 + idx; for (const e of list) out.set(e.data, base + e.off);
    return out;
  }

  // source: ArrayBuffer, Uint8Array or Blob (a File from a file input is a Blob: only the index and the files that are used get read)
  async function open(source) {
    let slice;
    if (typeof Blob !== 'undefined' && source instanceof Blob) slice = async (a, b) => new Uint8Array(await source.slice(a, b).arrayBuffer());
    else { const u = source instanceof Uint8Array ? source : new Uint8Array(source); slice = async (a, b) => u.subarray(a, b); }
    const head = await slice(0, 12), hv = new DataView(head.buffer, head.byteOffset, 12);
    if (head.length < 12 || hv.getUint32(0, true) !== MAGIC) throw new Error('not a KPK1 pack');
    const count = hv.getUint32(4, true), idxLen = hv.getUint32(8, true), ib = await slice(12, 12 + idxLen);
    if (ib.length < idxLen) throw new Error('pack index is cut off');
    const iv = new DataView(ib.buffer, ib.byteOffset, ib.length), map = new Map(), base = 12 + idxLen; let p = 0;
    for (let i = 0; i < count; i++) {
      const nl = iv.getUint16(p, true), name = td.decode(ib.subarray(p + 2, p + 2 + nl)); p += 2 + nl;
      map.set(name, { off: base + iv.getUint32(p, true), size: iv.getUint32(p + 4, true) }); p += 8;
    }
    return {
      has: n => map.has(n), names: () => [...map.keys()], size: n => (map.get(n) || {}).size,
      async bytes(n) { const e = map.get(n); if (!e) throw new Error('not in pack: ' + n); const b = await slice(e.off, e.off + e.size); if (b.length < e.size) throw new Error('pack is cut off at ' + n); return b; },
      async read(n) { const b = await this.bytes(n); return b.byteOffset === 0 && b.byteLength === b.buffer.byteLength ? b.buffer : b.slice().buffer; },
    };
  }

  const MIME = { png: 'image/png', jpg: 'image/jpeg', json: 'application/json', m4a: 'audio/mp4', wav: 'audio/wav', mp3: 'audio/mpeg', bin: 'application/octet-stream' };
  let pack = null, hits = 0, misses = 0;
  const norm = u => String(u).split('?')[0].split('#')[0].replace(/^\.?\//, '');
  const fetchOk = async u => { const r = await fetch(u); if (!r.ok) throw new Error(u + ' ' + r.status); return r; };
  const KData = {
    ready: Promise.resolve(),
    mount(p) { pack = p; return KData; }, unmount() { pack = null; }, get mounted() { return !!pack; },
    has: u => !!pack && pack.has(norm(u)),
    stats: () => ({ hits, misses }),
    async buf(u) { if (pack && pack.has(norm(u))) { hits++; return pack.read(norm(u)); } misses++; return (await fetchOk(u)).arrayBuffer(); },
    async json(u) { if (pack && pack.has(norm(u))) { hits++; return JSON.parse(td.decode(await pack.bytes(norm(u)))); } misses++; return (await fetchOk(u)).json(); },
    // null when there is no such file (the language files and a few optional ones)
    async jsonOr(u, dflt) { try { return await KData.json(u); } catch (e) { return dflt === undefined ? null : dflt; } },
    // a dropped download must not end the load (tester 2026-12-19: "load failed: img ..."): two more tries, with a changed address so a bad cached answer is not reused
    img(u) {
      const again = (n, ms) => () => new Promise(r => setTimeout(r, ms)).then(() => KData.img1(u + (u.includes('?') ? '&' : '?') + 'retry=' + n));
      return KData.img1(u).catch(again(1, 500)).catch(again(2, 2000));
    },
    img1(u) {
      return new Promise((res, rej) => {
        const i = new Image(); let url = null;
        i.onload = () => { if (url) URL.revokeObjectURL(url); res(i); }; i.onerror = () => { if (url) URL.revokeObjectURL(url); rej(new Error('img ' + u)); };
        if (pack && pack.has(norm(u))) { hits++; const n = norm(u); pack.bytes(n).then(b => { url = URL.createObjectURL(new Blob([b], { type: MIME[n.split('.').pop()] || 'image/png' })); i.src = url; }, rej); }
        else { misses++; i.src = u; }
      });
    },
  };
  // CSS url(...) in the HTML, in style attributes and in the style sheets cannot go through KData.img. cssFix() points them at blob URLs made from the pack
  // and keeps doing it for elements added later. It is a first step: the 404s for the first paint are still sent. A service worker (web) or the shell's
  // request hook (Android WebView, desktop webview) removes them, see docs/NATIVE_PLAN.md.
  const blobs = new Map();
  function blobUrl(n) { if (!blobs.has(n)) blobs.set(n, pack.bytes(n).then(b => URL.createObjectURL(new Blob([b], { type: MIME[n.split('.').pop()] || 'application/octet-stream' })))); return blobs.get(n); }
  const URLRE = /url\((['"]?)([^'")]+)\1\)/g;
  async function fixValue(v) { const names = []; v.replace(URLRE, (m, q, u) => { if (pack && pack.has(norm(u))) names.push(norm(u)); return m; }); if (!names.length) return v; const map = {}; for (const n of names) map[n] = await blobUrl(n); return v.replace(URLRE, (m, q, u) => map[norm(u)] ? 'url("' + map[norm(u)] + '")' : m); }
  async function fixEl(el) { try { const st = el.getAttribute && el.getAttribute('style'); if (st && st.includes('url(') && !st.includes('blob:')) { const v = await fixValue(st); if (v !== st) el.setAttribute('style', v); } } catch (e) { } }
  KData.cssFix = async function (doc) {
    doc = doc || document; await Promise.all([...doc.querySelectorAll('[style*="url("]')].map(fixEl));
    for (const sh of [...doc.styleSheets]) { let rules; try { rules = sh.cssRules; } catch (e) { continue; } for (const r of rules) if (r.style && r.style.backgroundImage && r.style.backgroundImage.includes('url(')) { const v = await fixValue(r.style.backgroundImage); if (v !== r.style.backgroundImage) r.style.backgroundImage = v; } }
    if (!KData._mo && typeof MutationObserver !== 'undefined') { KData._mo = new MutationObserver(ms => { for (const m of ms) { if (m.type === 'attributes') fixEl(m.target); else for (const n of m.addedNodes) if (n.nodeType === 1) { fixEl(n); if (n.querySelectorAll) n.querySelectorAll('[style*="url("]').forEach(fixEl); } } }); KData._mo.observe(doc.documentElement, { attributes: true, attributeFilter: ['style'], childList: true, subtree: true }); }
  };
  // The player's own import (import.html): everything built from the IPA is kept in this browser's IndexedDB: 'pack' (a KPK1 pack, as a plain buffer: WebKit refuses Blobs in IndexedDB in private windows), 'audio/<name>.caf' (the original sound files) and 'meta'
  const idb = (mode, fn) => new Promise((ok, no) => { const q = indexedDB.open('katamari-import', 1); q.onupgradeneeded = () => q.result.createObjectStore('f'); q.onerror = () => no(q.error); q.onsuccess = () => { const t = q.result.transaction('f', mode), r = fn(t.objectStore('f')); t.oncomplete = () => { q.result.close(); ok(r && r.result); }; t.onerror = t.onabort = () => { q.result.close(); no(t.error || new Error('the browser did not save the data')); }; }; });
  const KStore = { get: k => idb('readonly', s => s.get(k)), put: (k, v) => idb('readwrite', s => s.put(v, k)), clear: () => idb('readwrite', s => s.clear()), VERSION: 1 };
  async function openStore() {
    const meta = await KStore.get('meta'); if (!meta || meta.version !== KStore.VERSION) return null; const pk = await open(await KStore.get('pack')), au = new Set(meta.audio);
    return { has: n => pk.has(n) || au.has(n), names: () => pk.names().concat(meta.audio), size: n => pk.size(n), bytes: async n => au.has(n) ? new Uint8Array(await KStore.get(n)) : pk.bytes(n), async read(n) { return au.has(n) ? KStore.get(n) : pk.read(n); }, meta };
  }
  const flag = () => { try { return localStorage.getItem('kimport') === '1'; } catch (e) { return false; } };
  if (typeof indexedDB !== 'undefined' && typeof document !== 'undefined' && flag() && !/[?&](kpk|noimport)=/.test(root.location.search)) KData.ready = (async () => {
    const s = await openStore(); if (!s) { localStorage.removeItem('kimport'); return; }
    KData.imported = true; KData.mount(s); if (document.readyState === 'loading') await new Promise(ok => document.addEventListener('DOMContentLoaded', ok)); await KData.cssFix();
  })().catch(e => { console.error('import', e); });
  // The public release has no game files on the server (tools/make_release.js writes KNOGAME into the page): without an import, go to the import page
  if (root.KNOGAME && typeof document !== 'undefined' && !/[?&]kpk=/.test(root.location.search)) KData.ready = KData.ready.then(() => { if (!KData.imported) { root.location.replace('import.html'); return new Promise(() => { }); } });
  // ?kpk=<url> mounts a pack before the page starts; the page awaits KData.ready
  try {
    const m = root.location && /[?&]kpk=([^&]+)/.exec(root.location.search);
    if (m) KData.ready = (async () => { const r = await fetchOk(decodeURIComponent(m[1])); KData.mount(await open(await r.arrayBuffer())); if (typeof document !== 'undefined') { if (document.readyState === 'loading') await new Promise(ok => document.addEventListener('DOMContentLoaded', ok)); await KData.cssFix(); } })().catch(e => { console.error('pack', e); });
  } catch (e) { /* node */ }

  const api = { build, open, MAGIC, KData, KStore, openStore };
  root.KPack = api; root.KData = KData;
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
})(typeof window !== 'undefined' ? window : globalThis);
