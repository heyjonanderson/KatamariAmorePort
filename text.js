// Strings and the King's dialogue box, shared by menu.html and game.html.
// Strings come from English.lproj/STRING.dat (data/strings_en.json, exported by tools/export_strings.py). Typing speed is a guess (ASSUMPTIONS A40).
(function (root) {
  let T = null, pack = 1;
  // The original's lookup (FUN_00037e54 and FUN_00037ec0): add the stage pack's digit for packs 2 and 3 (pack 1 stays plain), then take the first name that STARTS with that text,
  // so "STORY_RES01" is STORY_RES011 in pack 1 and STORY_RES012 in pack 2. A leading '=' skips the digit (the original does that for STORY_RES002). Names with no pack form fall back to the plain name (A105)
  const setPack = p => { pack = p; };
  const group = name => { const ex = name[0] === '='; if (ex) name = name.slice(1); let i = ex ? -1 : T.names.findIndex(n => n[0].startsWith(pack > 1 ? name + pack : name)); if (i < 0) i = T.names.findIndex(n => n[0].startsWith(name)); if (i < 0) return [];
    const st = T.names[i][1], nx = i + 1 < T.names.length ? T.names[i + 1][1] : T.strings.length; return T.strings.slice(st, nx).map(s => s.replace(/\0/g, '')); };
  // the same lookup, but the group is exactly n strings long. The original declares each group's size (FUN_00037dc4), and the opening story's groups are longer than the name table's gaps show (STORY_DEMO1 holds 16 strings, 2 holds 18, 3 holds 16)
  const groupN = (name, n) => { const ex = name[0] === '='; if (ex) name = name.slice(1); let i = ex ? -1 : T.names.findIndex(m => m[0].startsWith(pack > 1 ? name + pack : name)); if (i < 0) i = T.names.findIndex(m => m[0].startsWith(name)); if (i < 0) return []; const st = T.names[i][1]; return T.strings.slice(st, st + n).map(s => s.replace(/\0/g, '')); };
  // markers in the original text: '&' = wait for a tap, '$' = end of the block, 'F1' = a big-number line, '#word#' = highlighted word
  const clean = s => s.replace(/\n?&\n?\$?/g, '').replace(/\n?\$/g, '').replace(/\nF1\n?/g, '\n').replace(/^F1\n?/, '').replace(/#/g, '').replace(/　/g, ' ').trim();
  const fmtTime = sec => { const t = Math.floor(sec + 1e-6), m = Math.floor(t / 60), s = t % 60, a = group('TIME_MIN')[0], b = group('TIME_AND')[0], c = group('TIME_SEC')[0]; return (m ? m + a : '') + (m && s ? b : '') + (s || !m ? s + c : ''); };
  function fill(s, v) { v = v || {}; return s.replace(/\[GOAL\]/g, v.goal || '').replace(/\[TIME\]/g, v.time || '').replace(/\[SIZE\]/g, v.size || '').replace(/\[SCORE\]/g, v.score || ''); }
  const pages = (names, v) => [].concat(...names.map(n => Array.isArray(n) ? n : group(n))).map(s => fill(clean(s), v));
  // Dialog: types text out, tap / Enter / Space finishes the page, then advances. el = the box element, with .t (text) and .n (arrow)
  // The part not typed yet is there but hidden, so the box has its final size from the start, as in the original. rb = { page, from, to }: letters drawn in rainbow colours ("Royal Rainbow!")
  const RB = ['#e8175d', '#ff8c1a', '#ffe21a', '#3ddc3d', '#2ec4ff', '#3a7bff', '#a04dff'];
  function dialog(el, list, done, onPage, rb) {
    const paint = k => { const s = list[i], sp = (x, st) => { const e = document.createElement('span'); e.textContent = x; if (st) Object.assign(e.style, st); t.appendChild(e); }; t.textContent = '';
      if (rb && rb.page === i) for (let j = 0; j < s.length; j++) sp(s[j], { visibility: j < k ? 'visible' : 'hidden', color: j >= rb.from && j < rb.to ? RB[(j - rb.from) % RB.length] : '' });
      else { sp(s.slice(0, k)); if (k < s.length) sp(s.slice(k), { visibility: 'hidden' }); } };
    const t = el.querySelector('.t'), n = el.querySelector('.n'); let i = 0, c = 0, timer = null, fin = false;
    const SPEED = 15, talk = on => { if (window.KSnd && KSnd.talk) KSnd.talk(on); };   // one letter every 2 frames, with the King's voice running (FUN_0003fa9c, and 14 letters a second in the High School video, A247)
    // a line of the original stays one line: where the device's font is wider, the text gets a little smaller instead of breaking in odd places (Tom 2026-12-23)
    const fitText = () => { t.style.fontSize = ''; if (!el.classList.contains('kb')) return; const fs = parseFloat(getComputedStyle(t).fontSize), m = document.createElement('span'); m.style.cssText = 'position:absolute;visibility:hidden;white-space:pre;left:0;top:0'; t.appendChild(m); let w = 0; for (const l of list[i].split('\n')) { m.textContent = l; w = Math.max(w, m.offsetWidth); } m.remove(); const st = getComputedStyle(el), max = parseFloat(st.maxWidth) - parseFloat(st.paddingLeft) - parseFloat(st.paddingRight) - 1; if (max > 0 && w > max) t.style.fontSize = Math.max(fs * 0.7, fs * max / w) + 'px'; };
    function show() { onPage && onPage(i); c = 0; fin = false; n.style.visibility = 'hidden'; fitText(); paint(0); talk(true); clearInterval(timer); timer = setInterval(() => { c += SPEED / 60; const k = Math.floor(c); paint(k); if (k >= list[i].length) { clearInterval(timer); talk(false); fin = true; n.style.visibility = 'visible'; } }, 1000 / 60); }
    function next() { if (!fin) { clearInterval(timer); talk(false); paint(list[i].length); fin = true; n.style.visibility = 'visible'; return; } i++; if (i >= list.length) { clearInterval(timer); done && done(); return; } show(); }
    const key = e => { if (e.code === 'Enter' || e.code === 'Space') { e.preventDefault(); next(); } };
    el.onclick = next; document.addEventListener('keydown', key);
    show();
    return { next, stop() { clearInterval(timer); talk(false); document.removeEventListener('keydown', key); el.onclick = null; } };
  }
  // fit a 480x320 box (the art's native size) into the window
  function fit(box) { const f = () => { const s = Math.min(innerWidth / 480, innerHeight / 320); box.style.transform = `translate(${(innerWidth - 480 * s) / 2}px,${(innerHeight - 320 * s) / 2}px) scale(${s})`; }; addEventListener('resize', f); setInterval(f, 400); f(); }   // the interval covers panes that resize without telling the page
  // Languages: the app ships STRING.dat for six languages (exported by tools/export_strings.py). The choice is kept in localStorage (A77)
  const LANGS = [['en', 'English'], ['fr', 'Français'], ['de', 'Deutsch'], ['it', 'Italiano'], ['es', 'Español'], ['ja', '日本語']];
  if (root.KLang && root.KLang.korean) LANGS.push(['ko', '한국어']);   // not in the app: ko.js lies over the English. Hidden until a Korean reader has checked it (owner 2026-12-23): ?korean=1 shows it, ?korean=0 hides it again
  let lang = 'en'; try { const l = localStorage.getItem('kl_lang'); if (LANGS.some(x => x[0] === l)) lang = l; } catch (e) {}
  const nextLang = () => { const c = LANGS[(LANGS.findIndex(x => x[0] === lang) + 1) % LANGS.length][0]; try { localStorage.setItem('kl_lang', c); } catch (e) {} return c; };
  // Slips of the original: single full-width letters in the Western texts, seen as 'High Schoo l' and ' That was' (Nonny 2026-12-23, A247)
  function narrow(T) { if (lang !== 'ja' && T && T.strings) T.strings = T.strings.map(s => s.replace(/[\uff01-\uff5e]/g, c => String.fromCharCode(c.charCodeAt(0) - 0xfee0))); }
  const base = () => lang === 'ko' ? 'en' : lang;
  async function load() { T = await (root.KData ? (await root.KData.ready, root.KData.json('data/strings_' + base() + '.json?v=14')) : (await fetch('data/strings_' + base() + '.json?v=14')).json()); narrow(T); if (lang === 'ko' && root.KKo) for (const i in root.KKo.strings) T.strings[i] = root.KKo.strings[i]; return root.KText; }
  const fnv = s => { let h = 0x811c9dc5; for (const b of new TextEncoder().encode(s.trim())) h = Math.imul(h ^ b, 0x01000193) >>> 0; return h.toString(16); };   // the key of a text in ko.js
  const table = kind => async st => { const o = await root.KData.jsonOr('data/' + st + '/' + kind + '_' + base() + '.json'); if (o && lang === 'ko' && root.KKo) for (const k in o) o[k] = root.KKo.text[fnv(o[k])] || o[k]; return o; };
  const names = table('names'), info = table('info');   // object names and Collection texts of a stage in the chosen language
  const fmtSize = cm => { const t = Math.floor(Math.fround(Math.fround(cm) * 10) + 1e-6), m = Math.floor(t / 1000), c = Math.floor((t % 1000) / 10), mm = t % 10; return m > 0 ? m + 'm' + String(c).padStart(2, '0') + 'cm' + mm + 'mm' : c > 0 ? c + 'cm' + mm + 'mm' : mm + 'mm'; };   // A72
  root.KText = { load, setPack, LANGS, nextLang, get lang() { return lang; }, names, info, group, groupN, clean, fill, pages, fmtTime, fmtSize, dialog, fit };
})(window);
