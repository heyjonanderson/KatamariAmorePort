// Step 1 of the native plan: the JS importer pieces (ipa.js). Synthetic zip, .dat and images always; with APP=<unzipped app folder or IPA> also every UI image
// of the .dat files in ui/ is decoded and compared pixel by pixel with the checked-in PNGs (those were made by tools/img.py).
const fs = require('fs'), path = require('path'), zlib = require('zlib'), cp = require('child_process'), I = require('../ipa.js'), root = path.join(__dirname, '..');
let bad = 0; const chk = (c, m) => { console.log(c ? 'ok  ' : 'FAIL', m); if (!c) bad++; };
function pngDecode(b) {   // RGBA 8 bit and 8 bit palette PNGs as written by PIL (all five filters)
  let p = 8, w = 0, h = 0, ct = 0, pal = null, trns = null; const idat = [];
  while (p < b.length) { const n = b.readUInt32BE(p), t = b.toString('latin1', p + 4, p + 8), d = b.subarray(p + 8, p + 8 + n); if (t === 'IHDR') { w = d.readUInt32BE(0); h = d.readUInt32BE(4); ct = d[9]; if (d[8] !== 8) throw new Error('bit depth ' + d[8]); } else if (t === 'PLTE') pal = d; else if (t === 'tRNS') trns = d; else if (t === 'IDAT') idat.push(d); p += 12 + n; }
  const bpp = ct === 6 ? 4 : ct === 2 ? 3 : ct === 3 ? 1 : ct === 0 ? 1 : ct === 4 ? 2 : 0, raw = zlib.inflateSync(Buffer.concat(idat)), stride = w * bpp, px = Buffer.alloc(h * stride);
  for (let y = 0; y < h; y++) { const f = raw[y * (stride + 1)], r = raw.subarray(y * (stride + 1) + 1, (y + 1) * (stride + 1)), o = y * stride; for (let x = 0; x < stride; x++) { const a = x >= bpp ? px[o + x - bpp] : 0, up = y ? px[o - stride + x] : 0, c = x >= bpp && y ? px[o - stride + x - bpp] : 0; let v = r[x]; if (f === 1) v += a; else if (f === 2) v += up; else if (f === 3) v += (a + up) >> 1; else if (f === 4) { const pp = a + up - c, pa = Math.abs(pp - a), pb = Math.abs(pp - up), pc = Math.abs(pp - c); v += pa <= pb && pa <= pc ? a : pb <= pc ? up : c; } px[o + x] = v & 255; } }
  const out = Buffer.alloc(w * h * 4);
  for (let i = 0; i < w * h; i++) { if (ct === 6) px.copy(out, i * 4, i * 4, i * 4 + 4); else if (ct === 2) { px.copy(out, i * 4, i * 3, i * 3 + 3); out[i * 4 + 3] = 255; } else if (ct === 3) { const k = px[i]; out[i * 4] = pal[k * 3]; out[i * 4 + 1] = pal[k * 3 + 1]; out[i * 4 + 2] = pal[k * 3 + 2]; out[i * 4 + 3] = trns && k < trns.length ? trns[k] : 255; } else if (ct === 4) { out[i * 4] = out[i * 4 + 1] = out[i * 4 + 2] = px[i * 2]; out[i * 4 + 3] = px[i * 2 + 1]; } else { out[i * 4] = out[i * 4 + 1] = out[i * 4 + 2] = px[i]; out[i * 4 + 3] = 255; } }
  return { w, h, rgba: out };
}
(async () => {
  // 1. images: 4 bit with RGB palette, 8 bit with RGBA palette, direct RGB and direct RGBA
  const be16 = n => [n >> 8, n & 255], mk = (flags, cnt, w, h, body) => Uint8Array.from([0, flags, ...be16(cnt), ...be16(w), ...be16(h), ...body]);
  const p4 = mk(0, 2, 3, 1, [255, 0, 0, 0, 0, 255, 0x01, 0x00]);   // 3 pixels: idx 0, 1, 0 (high nibble first): bytes 0x01 0x00
  let r = I.imageDecode(p4); chk(Buffer.from(r.rgba).toString('hex') === 'ff0000ff0000ffff' + 'ff0000ff', '4 bit palette image, high nibble first');
  const p8 = mk(9, 2, 2, 1, [10, 20, 30, 40, 50, 60, 70, 80, 1, 0]); r = I.imageDecode(p8); chk(Buffer.from(r.rgba).toString('hex') === '32 3c 46 50 0a 14 1e 28'.replace(/ /g, ''), '8 bit RGBA palette image');
  const d3 = mk(0x10, 0, 1, 1, [1, 2, 3]); r = I.imageDecode(d3); chk(Buffer.from(r.rgba).toString('hex') === '010203ff', 'direct RGB');
  const d4 = mk(0x11, 0, 1, 1, [1, 2, 3, 4]); r = I.imageDecode(d4); chk(Buffer.from(r.rgba).toString('hex') === '01020304', 'direct RGBA');
  const png = await I.pngEncode(2, 2, Uint8Array.from([1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16])), back = pngDecode(Buffer.from(png)); chk(back.w === 2 && back.rgba.toString('hex') === '0102030405060708090a0b0c0d0e0f10', 'PNG writer round trip');
  // 2. .dat container: two chunks, one image and one other
  const chunk = pl => Uint8Array.from([0, 0, 0, pl.length + 4 - 4 + 0, ...[]]);   // placeholder, replaced below
  const c1 = Uint8Array.from([0, 0, 0, p4.length, ...p4]), c2 = Uint8Array.from([0, 0, 0, 3, 7, 8, 9]);
  const ent = (t, nm, off) => [t, ...Buffer.from(nm.padEnd(8, ' ')), 0, 0, off >> 8, off & 255].slice(0, 13);
  const off2 = c1.length, tbl = [...ent(1, 'IMG1', 0).slice(0, 9), 0, 0, 0, 0, ...ent(4, 'TBL1', off2).slice(0, 9), 0, 0, off2 >> 8, off2 & 255];
  const dat = Uint8Array.from([0, 0, 0, 27, 2, ...tbl, ...c1, ...c2]); void chunk;
  const ents = I.datParse(dat); chk(ents.length === 2 && ents[0].name === 'IMG1' && ents[0].type === 1 && ents[1].name === 'TBL1' && ents[1].payload.length === 3 && ents[0].payload.length === p4.length, '.dat container parse');
  // 3. zip, written by python (stored and deflated entries) in an IPA-like layout
  const tmp = '/tmp/ipa_test.zip'; fs.writeFileSync('/tmp/ipa_dat.bin', dat);
  cp.execFileSync('python3', ['-c', `import zipfile;z=zipfile.ZipFile('${tmp}','w');z.write('/tmp/ipa_dat.bin','Payload/Test.app/UI.dat',zipfile.ZIP_DEFLATED);z.writestr('Payload/Test.app/readme.txt','hello'*50,zipfile.ZIP_STORED);z.writestr('Payload/Test.app/big.bin',bytes(range(256))*400,zipfile.ZIP_DEFLATED);z.close()`]);
  const zb = new Uint8Array(fs.readFileSync(tmp)), z = I.zipOpen(zb); chk(z.names().length === 3 && Buffer.from(await z.read('Payload/Test.app/readme.txt')).toString() === 'hello'.repeat(50) && (await z.read('Payload/Test.app/big.bin')).length === 102400 && Buffer.compare(Buffer.from(await z.read('Payload/Test.app/UI.dat')), Buffer.from(dat)) === 0, 'zip: stored and deflated entries');
  const app = I.appFromZip(zb), out = await I.decodeImages(app); chk(Object.keys(out).join() === 'tex/UI/IMG1.png' && pngDecode(Buffer.from(out['tex/UI/IMG1.png'])).rgba.toString('hex') === 'ff0000ff0000ffffff0000ff', 'app from zip, images decoded to PNG');
  // 4. real data
  if (process.env.APP) {
    let app2; const A = process.env.APP;
    if (fs.statSync(A).isDirectory()) app2 = { list: () => fs.readdirSync(A).filter(n => fs.statSync(path.join(A, n)).isFile()), read: async n => new Uint8Array(fs.readFileSync(path.join(A, n))) }; else app2 = I.appFromZip(new Uint8Array(fs.readFileSync(A)));
    const UI = ['GAMEDT2x', 'IMAGE', 'KING', 'LOGOE', 'MODE', 'OP1', 'OP2', 'OP3', 'SDEMO_2x', 'SELECT', 'TITLE', 'ALBUM', 'EXTRA', 'SCORE', 'SHOP'], imgs = await I.decodeImages(app2, UI); let n = 0, same = 0, missing = 0, diff = [];
    for (const [k, v] of Object.entries(imgs)) { const f = path.join(root, 'ui', k.slice(4)); n++; if (!fs.existsSync(f)) { missing++; continue; } const a = pngDecode(Buffer.from(v)), b = pngDecode(fs.readFileSync(f)); if (a.w === b.w && a.h === b.h && Buffer.compare(a.rgba, b.rgba) === 0) same++; else diff.push(k); }
    console.log({ images: n, same, missing, different: diff.slice(0, 5) }); chk(n > 100 && same === n && missing === 0, 'every UI image decodes to the same pixels as the checked-in PNG');
    // stage textures (S###MAPT and S###OBJT) against data/S###/tex
    const all = await I.decodeImages(app2, null); let tn = 0, tsame = 0; const tdiff = [];
    for (const [k, v] of Object.entries(all)) { const m = /^tex\/S(\d{3})(?:MAPT|OBJT)\/(.+)$/.exec(k); if (!m) continue; const f = path.join(root, 'data', 'S' + m[1], 'tex', m[2]); if (!fs.existsSync(f)) continue; tn++; const a = pngDecode(Buffer.from(v)), b = pngDecode(fs.readFileSync(f)); if (a.w === b.w && a.h === b.h && Buffer.compare(a.rgba, b.rgba) === 0) tsame++; else tdiff.push(k); }
    console.log({ stageTextures: tn, same: tsame, different: tdiff.slice(0, 5), allImages: Object.keys(all).length }); chk(tn > 500 && tsame === tn, 'stage textures decode to the same pixels as data/S###/tex');
  } else console.log('(set APP=<app folder or IPA> to compare with the real files)');
  process.exit(bad ? 1 : 0);
})().catch(e => { console.error(e); process.exit(1); });
