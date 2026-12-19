async function build(app, K, ctx) {
  const files = {};

  const list = app.list() || [];
  const byName = new Map();
  for (const n of list) {
    const s = String(n);
    const base = s.slice(s.lastIndexOf('/') + 1);
    const key = base.replace(/\.dat$/i, '').toLowerCase();
    if (!byName.has(key)) byName.set(key, s);
  }

  const want = [
    'GAMEDT2x', 'IMAGE', 'KING', 'LOGOE', 'MODE',
    'OP1', 'OP2', 'OP3', 'SDEMO_2x', 'SELECT',
    'TITLE', 'ALBUM', 'EXTRA', 'SCORE', 'SHOP'
  ];

  for (const name of want) {
    const full = byName.get(name.toLowerCase());
    if (full === undefined) continue;

    let chunks;
    try {
      const u8 = await app.read(full);
      chunks = K.datParse(u8);
    } catch (e) {
      continue;
    }
    if (!chunks) continue;

    const sizes = {};
    for (const c of chunks) {
      if (c.type !== 1) continue;
      let img;
      try {
        img = K.imageDecode(c.payload);
      } catch (e) {
        continue;
      }
      if (!img || !img.rgba) continue;
      const w = img.w | 0;
      const h = img.h | 0;
      let png;
      try {
        png = await K.pngEncode(w, h, img.rgba);
      } catch (e) {
        continue;
      }
      files['ui/' + name + '/' + c.name + '.png'] = png;
      sizes[c.name] = [w, h];
    }

    files['ui/' + name + '/sizes.json'] = JSON.stringify(sizes);
  }

  return files;
}

const api = { build };
(typeof window !== 'undefined' ? window : globalThis).KImp_ui = api;
if (typeof module !== 'undefined' && module.exports) module.exports = api;
