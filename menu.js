// Title -> mode select -> stage select -> the King's briefing -> game.html. Art and text are the original's; layout, timings and transitions are guesses (ASSUMPTIONS A38-A41).
'use strict';
const $ = id => document.getElementById(id);
const qs = new URLSearchParams(location.search);
const PACKS = [null, ['S001', 'S002', 'S003', 'S004', 'S005', 'S006'], ['S008', 'S009', 'S010', 'S011', 'S012', 'S013'], ['S015', 'S016', 'S017', 'S018', 'S019', 'S020']];   // S007, S014 and S021 are the extra mini-game stages, not ported (A104)
let pack = Math.min(3, Math.max(1, parseInt(qs.get('pack'), 10) || 1)); const STAGES = () => PACKS[pack];
const EXTRA = ['S007', 'S014', 'S021'];   // the mini-game stage of each pack
const PLAYABLE = 6;                                   // all six stages of every pack run (pack 1 stages 2 to 6 are bot-tested, packs 2 and 3 are not yet: flagged)
const MODES = [
  { id: 'story', name: 'Story', info: 0 },
  { id: 'timeattack', name: 'Time Attack', info: 1 },
  { id: 'eternal', name: 'Eternal', info: -1 },
  { id: 'exact', name: 'Exact Size', info: 2 },
];
// Mode button labels in each language. These are MY wording (the original draws them as pictures), see A77
const MODE_NAMES = { en: ['Story', 'Time Attack', 'Eternal', 'Exact Size'], fr: ['Histoire', 'Contre la montre', 'Éternel', 'Taille exacte'], de: ['Geschichte', 'Zeitangriff', 'Ewig', 'Exakte Größe'], it: ['Storia', 'Contro il tempo', 'Eterno', 'Misura esatta'], es: ['Historia', 'Contrarreloj', 'Eterno', 'Tamaño exacto'], ja: ['ストーリー', 'タイムアタック', 'エターナル', 'ジャストサイズ'] };
{ const n = (window.KKo && KText.lang === 'ko' ? KKo.modes : MODE_NAMES[(window.KText && KText.lang) || 'en']) || MODE_NAMES.en; MODES.forEach((x, i) => { x.name = n[i]; }); MODES.push(MODES.splice(2, 1)[0]); }   // shown as Story, Time Attack, Exact Size, Eternal (Nonny 2026-12-22)
// The Trial Level is from the free version, so its name and blurb are not in the paid game's text: my wording. {0} is the stage name in the chosen language
const TRIAL_TEXT = {
  en: ['Trial Level', 'The short version of {0}: its own object layout, 2 minutes, grow as big as you can.'],
  fr: ['Niveau d’essai', 'La version courte de {0} : des objets placés autrement, 2 minutes, grossissez au maximum.'],
  de: ['Testlevel', 'Die kurze Version von {0}: andere Objekte, 2 Minuten, werde so groß wie möglich.'],
  it: ['Livello di prova', 'La versione breve di {0}: oggetti disposti diversamente, 2 minuti, diventa più grande che puoi.'],
  es: ['Nivel de prueba', 'La versión corta de {0}: objetos colocados de otra forma, 2 minutos, crece todo lo que puedas.'],
  ja: ['トライアルレベル', '{0}の短縮版。アイテムの配置が違います。2分間でできるだけ大きくしよう。'],
};
const trialText = () => (window.KKo && KText.lang === 'ko' ? KKo.trial : TRIAL_TEXT[(window.KText && KText.lang) || 'en']) || TRIAL_TEXT.en;
let mode = qs.get('mode') || 'story', stageIdx = 0, plays = null, dlg = null;
let nav = 0;   // counts the screens shown, so something that was still loading does not open over a newer screen (A269)
const show = id => { nav++; for (const s of document.querySelectorAll('.scr')) s.classList.toggle('on', s.id === id); };
const KT = window.KText;

// The two logos, half a second in, two seconds, half a second out, then the title comes out of white over a second (states 3 to 10 of FUN_0002e8d8, fade kind 0 is white, A247, A254). A tap goes on to the next picture, as in the original
function logo() {
  show('sLogo'); if (KSnd.preBgm) KSnd.preBgm(['KD_BGM_00', 'KD_BGM_01', 'KD_BGM_02']); const g = [$('lg1'), $('lg2')], IN = 0.5, HOLD = 2; let i = 0, t0 = performance.now(), on = true;
  const next = () => { g[i].style.opacity = 0; i++; t0 = performance.now(); if (i > 1) { on = false; $('sLogo').onclick = null; document.removeEventListener('keydown', next); title(); const b = $('tBlk'); b.style.transition = 'none'; b.style.opacity = 1; void b.offsetWidth; b.style.transition = 'opacity 1s linear'; b.style.opacity = 0; } };
  const tick = () => { if (!on) return; const t = (performance.now() - t0) / 1000; g[i].style.opacity = t < IN ? t / IN : t < IN + HOLD ? 1 : Math.max(0, 1 - (t - IN - HOLD) / IN); if (t > 2 * IN + HOLD) next(); requestAnimationFrame(tick); };
  $('sLogo').onclick = next; document.addEventListener('keydown', next); tick();
}
function title() { show('sTitle'); KSnd.bgm('KD_BGM_00'); $('sTitle').onclick = () => { KSnd.se('KD_SE_common_00'); packScreen(); }; }

// Pack picker: names are STAGEPACK_TYPE1, blurbs STAGEPACK_DETAIL. Layout is mine (A104)
function packScreen() {
  KSnd.bgm('KD_BGM_01'); show('sPack'); $('sTitle').onclick = null; KT.setPack(1); $('pkHdr').textContent = KT.group('STAGEPACK_SELECT')[0];
  const ty = KT.group('STAGEPACK_TYPE1'), box = $('pkBtns'); box.innerHTML = '';
  for (let p = 1; p <= 3; p++) {
    const b = document.createElement('div'); b.className = 'btn ' + (p === pack ? 'y' : 'g'); b.style.left = '90px'; b.style.top = (34 + (p - 1) * 78) + 'px'; b.textContent = ty[p - 1];
    const sm = document.createElement('div'); sm.className = 'info'; sm.style.top = (34 + (p - 1) * 78 + 44) + 'px'; sm.style.fontSize = '11px'; sm.style.color = '#234'; sm.style.textShadow = '0 1px 2px #fff8'; sm.textContent = (KT.group('STAGEPACK_DETAIL')[p - 1] || '').replace('\n', ' '); box.appendChild(sm);
    b.onclick = () => { KSnd.se('KD_SE_common_00'); pack = p; stageScreen(); };   // the original asks pack, then stage, then mode: the mode screen's setup turns (pack, stage slot) into the global stage index first (FUN_00038ea4 state 9, A128)
    box.appendChild(b);
  }
}

function modeScreen() {
  KSnd.bgm('KD_BGM_01'); show('sMode'); $('sTitle').onclick = null; KT.setPack(pack); $('mHdr').textContent = KT.group('SELECT_MODE')[0];
  const box = $('mBtns'); box.innerHTML = ''; $('mInfo').textContent = '';
  const list = MODES.concat(stageIdx === 0 && pack === 1 ? [{ id: 'trial', name: trialText()[0], info: -2 }] : []);   // A197: the free version's stage 1 layout
  $('mInfo').style.top = list.length > 4 ? '264px' : '236px';   // the fifth button reaches down to 260: the blurb goes under it, not over it (testers 2026-12-19)
  list.forEach((m, i) => {
    const b = document.createElement('div'); b.className = 'btn ' + (m.off ? 'g off' : (m.id === mode ? 'y' : 'g')); b.style.left = '170px'; b.style.top = (34 + i * 46) + 'px'; b.textContent = m.name;
    if (m.off) { const s = document.createElement('small'); s.textContent = KLang.tr('soon'); b.appendChild(s); }
    const info = () => { $('mInfo').textContent = m.info === -2 ? trialText()[1].replace('{0}', KT.group('STAGE_NAME')[0]) : m.info >= 0 ? KT.group('SELECT_MODEINFO')[m.info] : KT.group('SELECT_TAIL')[0]; };
    b.onmouseenter = info;
    b.onclick = () => { info(); if (m.off) return; KSnd.se('KD_SE_common_00'); mode = m.id; brief(stageIdx); };
    box.appendChild(b);
  });
  $('mBack').onclick = stageScreen;
}

// Stage unlock order (R2-F3): stage k+1 of a pack opens when Story is cleared on stage k. Testers can open everything with the button on the stage screen or ?unlock=all
const readOpt = () => { try { return JSON.parse(localStorage.getItem('kam_opt') || '{}') || {}; } catch (e) { return {}; } };
function stageOpen(i) {
  if (qs.get('unlock') === 'all' || readOpt().openAll) return true;
  try { const st = STAGES()[i - 1], r = (JSON.parse(localStorage.getItem('kam_rec') || '{}'))[st] || {}; return !!r.cleared; } catch (e) { return true; }
}
const stSay = t => { const n = $('stInfo'); n.textContent = ''; void n.offsetWidth; n.textContent = t; };   // the note over the stages, gone after 4 seconds
function stageScreen() {
  KSnd.bgm('KD_BGM_01'); show('sStage'); KT.setPack(pack); $('stHdr').textContent = KT.group('PACK_STAGE')[0]; $('stInfo').textContent = '';
  const names = KT.group('STAGE_NAME'), box = $('stTiles'); box.innerHTML = '';
  STAGES().forEach((st, i) => {
    const col = i % 3, row = Math.floor(i / 3), x = 22 + col * 156, y = 40 + row * 112, ax = (i % 2) * 202, ay = [1, 135, 269][Math.floor(i / 2)];   // thumbnails sit 2 across, 3 down in ModSTAG1 (A39; packs 2 and 3 checked against the images, same layout)
    const locked = i > 0 && i < PLAYABLE && !stageOpen(i);   // in each pack only stage 1 starts open; the next one opens when Story is cleared on the one before (testers 2026-12-05, from the original)
    const t = document.createElement('div'); t.className = 'tile' + (i >= PLAYABLE || locked ? ' off' : ''); t.style.left = x + 'px'; t.style.top = y + 'px'; t.style.backgroundImage = `url(ui/MODE/ModSTAG${pack}.png)`; t.style.backgroundPosition = `${-ax * 308 / 512 - 1}px ${-ay * 308 / 512 - 1}px`;
    const l = document.createElement('div'); l.className = 'tlab'; l.style.left = (x - 3) + 'px'; l.style.top = (y + 85) + 'px'; l.textContent = names[i] || st;
    box.appendChild(t); box.appendChild(l);
    { let r = {}; try { r = (JSON.parse(localStorage.getItem('kam_rec') || '{}'))[st] || {}; } catch (e) {}
      const txt = true ? (r.story ? KLang.tr('best') + ' ' + Math.floor(r.story / 60) + ':' + String(Math.floor(r.story % 60)).padStart(2, '0') : '') : mode === 'exact' ? (r.exactMm !== undefined ? 'best: off by ' + KT.fmtSize(r.exactMm / 10) : '') : (r[mode] ? 'best ' + (r[mode] >= 100 ? (r[mode] / 100).toFixed(2) + ' m' : r[mode].toFixed(1) + ' cm') : '');
      if (txt) { const f = document.createElement('div'); f.className = 'flag'; f.style.left = (x + 6) + 'px'; f.style.top = (y + 62) + 'px'; f.style.color = '#8dff8d'; f.textContent = (r.cleared ? '\u2713 ' : '') + txt; box.appendChild(f); } }
    if (i >= PLAYABLE) { const f = document.createElement('div'); f.className = 'flag'; f.style.left = (x + 6) + 'px'; f.style.top = (y + 6) + 'px'; f.textContent = 'not ported'; box.appendChild(f); }
    else if (locked) { const f = document.createElement('div'); f.className = 'flag'; f.style.left = (x + 6) + 'px'; f.style.top = (y + 6) + 'px'; f.textContent = KLang.tr('locked'); box.appendChild(f); }
    t.onclick = () => { if (i >= PLAYABLE) { stSay(KT.group('COMING_SOON')[0].replace('\n', ' ')); return; } if (locked) { stSay(KLang.tr('Clear Story mode on {0} to open this stage.', names[i - 1] || '')); return; } KSnd.se('KD_SE_common_00'); stageIdx = i; modeScreen(); };
  });
  { const col = (() => { try { return JSON.parse(localStorage.getItem('kam_col') || '{}'); } catch (e) { return {}; } })(), found = !!(col.extra && col.extra[pack - 1]) || qs.get('unlock') === 'extra' || qs.get('unlock') === 'all' || !!readOpt().openAll, b = $('stExtra'), nm = KT.group('STAGE_NAME')[6] || 'Extra Stage'; let r = {}; try { r = (JSON.parse(localStorage.getItem('kam_rec') || '{}'))[EXTRA[pack - 1]] || {}; } catch (e) {}
    b.textContent = found ? nm + (r.score ? '  (' + KLang.tr('best') + ' ' + r.score + ')' : '') : nm + ' (' + KLang.tr('locked') + ')'; b.className = 'small' + (found ? '' : ' off');
    b.onclick = () => { if (!found) { stSay(KLang.tr('Find the mini-game item in stage {0} of this pack.', pack === 1 ? 2 : pack === 2 ? 4 : 5)); return; } KSnd.se('KD_SE_common_00'); briefExtra(); }; }
  { const b = $('stOpen'), set = () => { b.textContent = KLang.tr(readOpt().openAll ? 'All stages and extras open (tap to lock)' : 'Open all stages and extras'); };
    set(); b.onclick = () => { const o = readOpt(); o.openAll = !o.openAll; try { localStorage.setItem('kam_opt', JSON.stringify(o)); } catch (e) {} stageScreen(); }; }
  $('stBack').onclick = packScreen; $('stPack').onclick = packScreen; $('stDemo').onclick = () => demo(stageScreen); $('stRec').onclick = () => recScreen('pack'); $('stAlb').onclick = () => albScreen('pack');
}


// Records: the clipboard art of SCORE.dat with the stage bests kept by game.js (kam_rec)
// Exact Size records: the original shows Not Good, Almost or Great (SCORE_SIZE strings 0 to 2) with the miss. GUESS: Great = exact, Almost = inside the stage's tolerance, Not Good = outside it (the result texts SIZE_RES03, 01 and 02 use the same split).
// Optional (kam_opt perfect): Far-off, Close and Perfect, as the tester suggested
function exLabel(r) {
  const o = (() => { try { return JSON.parse(localStorage.getItem('kam_opt') || '{}') || {}; } catch (e) { return {}; } })(), g = KT.group('SCORE_SIZE'), k = r.exactMm === 0 || r.exactPerfect ? 2 : r.exactTol !== undefined && r.exactMm <= r.exactTol ? 1 : 0;
  const txt = o.perfect || r.exactPerfect ? KLang.tr(['Far-off!', 'Close!', 'Perfect!'][k]) : (g[k] || '').replace(/[^!\uFF01]$/, '$&!'); return txt + ' ';
}
// The original's screen (FUN_00043a0c, FUN_00043b98, FUN_00043f18; A230): pack, then stage, on the left; the clipboard shows the four modes of the chosen stage at once, names in black and results in red, a question mark where there is none. The extra stage has one line, the score
function recScreen(si) {
  show('sRec'); KT.setPack(pack); const names = KT.group('STAGE_NAME'), sc = KT.group('SCORE_CONT'), Q = KT.group('QUESTION')[0] || '\uFF1F', packs = si === 'pack';
  let rec = {}; try { rec = JSON.parse(localStorage.getItem('kam_rec') || '{}'); } catch (e) {}
  const box = $('rcLst'), out = $('rcRows'); box.innerHTML = out.innerHTML = ''; $('rcHdr').textContent = sc[0]; $('rcMode').textContent = ''; $('rcT').textContent = packs ? KT.group('STAGEPACK_SELECT')[0] : '';
  const add = (txt, y, on, fn) => { const b = document.createElement('div'); b.className = 'abbtn' + (on ? ' sel' : ''); b.style.left = '7px'; b.style.width = '172px'; b.style.top = y + 'px'; b.textContent = txt; b.onclick = () => { KSnd.se('KD_SE_common_00'); fn(); }; box.appendChild(b); };
  $('rcBack').onclick = () => { KSnd.se('KD_SE_common_02'); if (packs) stageScreen(); else recScreen('pack'); };
  if (packs) { KT.group('STAGEPACK_TYPE1').slice(0, 3).forEach((n, p) => add(n, 110 + p * 48, false, () => { pack = p + 1; recScreen(); })); return; }
  for (let i = 0; i <= PLAYABLE; i++) add(names[i] || STAGES()[i] || 'Extra Stage', 54 + i * 36, i === si, () => recScreen(i));
  if (si === undefined) return;
  const extra = si >= PLAYABLE, r = rec[extra ? EXTRA[pack - 1] : STAGES()[si]] || {}, line = (txt, y, red) => { const d = document.createElement('div'); d.className = 'clip' + (red ? ' red' : ''); d.style.top = y + 'px'; d.textContent = txt; out.appendChild(d); };
  $('rcMode').textContent = names[si] || '';
  if (extra) { for (const [y, h] of [[158, 30], [222, 72]]) { const w = document.createElement('div'); w.className = 'rcwipe'; w.style.top = y + 'px'; w.style.height = h + 'px'; out.appendChild(w); } line(sc[5], 191); line(r.score ? r.score + ' pt' : Q, 207, true); return; }
  ['story', 'timeattack', 'exact', 'eternal'].forEach((m, k) => { line(sc[1 + k], 159 + 32 * k); line(m === 'story' ? (r.story ? KT.fmtTime(r.story) : Q) : m === 'exact' ? (r.exactMm !== undefined ? exLabel(r) + '\u00b1' + KT.fmtSize(r.exactMm / 10) : Q) : r[m] ? KT.fmtSize(r[m]) : Q, 175 + 32 * k, true); });
}

// Collection: the album book of ALBUM.dat. Items stuck on the ball when a story stage was cleared; the achievement and Extra stage counts come from the pickup rules in MonoHit.cppi (A114).
// Layout from the reference video (A206): a cover page with the stage, then 6 names a page on the left and the picture and text of the selected one on the right.
let albSt = null;   // the stage being shown: { si, st, items:[{name, label, model, desc, got, mm}], page, sel }
function albCol() { let col = { ach: {}, extra: [0, 0, 0], alb: {} }; try { col = Object.assign(col, JSON.parse(localStorage.getItem('kam_col') || '{}')); } catch (e) {} return col; }
function albScreen(step, arg) {
  show('sAlb'); KSnd.bgm('KD_BGM_05'); KT.setPack(pack); const al = KT.group('ALBUM'), col = albCol();
  $('abCover').style.display = ''; $('abItems').style.display = 'none'; $('abBg1').style.display = 'none';
  $('abHdr').textContent = al[1] || 'Collection'; $('abInfo').textContent = al[0] || '';
  const box = $('abLst'); box.innerHTML = ''; const add = (txt, y, fn) => { const b = document.createElement('div'); b.className = 'abbtn'; b.style.left = '34px'; b.style.width = '176px'; b.style.top = y + 'px'; b.textContent = txt; b.onclick = fn; box.appendChild(b); };
  if (step === 'stage') {
    const names = KT.group('STAGE_NAME'), n = STAGES().length;
    $('abLt').textContent = KT.group('PACK_STAGE')[0]; $('abLt').style.top = '14px'; $('abPill').textContent = KT.group('STAGEPACK_TYPE1')[pack - 1] || '';
    for (let i = 0; i <= PLAYABLE; i++) add(names[i] || STAGES()[i] || 'Extra Stage', 42 + i * 36, () => { KSnd.se('KD_SE_common_00'); albItems(i); });   // the seventh is the extra stage (video of the original's collection, A228)
    $('abBack').onclick = () => { KSnd.se('KD_SE_common_02'); albScreen('pack'); };
  } else {
    const ty = KT.group('STAGEPACK_TYPE1'); $('abLt').textContent = KT.group('STAGEPACK_SELECT')[0]; $('abLt').style.top = '70px'; $('abPill').textContent = '';
    for (let p = 1; p <= 3; p++) add(ty[p - 1], 110 + (p - 1) * 48, () => { KSnd.se('KD_SE_common_00'); pack = p; albScreen('stage'); });
    $('abBack').onclick = () => { KSnd.se('KD_SE_common_02'); stageScreen(); };
  }
}
async function albItems(si) {
  const st = si < PLAYABLE ? STAGES()[si] : EXTRA[pack - 1], col = albCol(), nav0 = ++nav;
  const [sj, nm, nmEn, inf] = await Promise.all([KData.json('data/' + st + '/stage.json?v=13'), KT.names(st), KData.jsonOr('data/' + st + '/names_en.json'), KT.info(st)]);
  if (nav !== nav0) return; const got = (col.alb || {})[st] || {}, seen = new Set(), items = [];
  for (const m of sj.mono) { if (seen.has(m.name) || (nmEn && !nmEn[m.name])) continue; seen.add(m.name);   // the last 5 (Pac-Man) and 6 (Galaga) entries have no name and are left out, as in the original (state 8 of FUN_00047ff0)
    const en = (nmEn || {})[m.name] || m.name; items.push({ name: m.name, label: (nm || {})[m.name] || en, model: m.model, desc: ((inf || {})[m.name] || '').replace(/\s+/g, ' '), got: !!(got[en] || got[(nm || {})[m.name]]) }); }
  albSt = { si, st, items, page: 0, sel: 0 };
  $('abCover').style.display = 'none'; $('abItems').style.display = ''; $('abBg1').style.display = '';
  $('abRet').onclick = () => { KSnd.se('KD_SE_common_02'); albScreen('stage'); }; $('abPrev').onclick = () => { KSnd.se('KD_SE_common_00'); albPage(-1); }; $('abNext').onclick = () => { KSnd.se('KD_SE_common_00'); albPage(1); };
  const box = $('abBtns'); box.innerHTML = '';
  for (let i = 0; i < 6; i++) { const b = document.createElement('div'); b.className = 'abbtn'; b.style.left = '12px'; b.style.width = '214px'; b.style.top = (52 + i * 35.8) + 'px'; b.onclick = () => { KSnd.se('KD_SE_common_01'); albSt.sel = albSt.page * 6 + i; albDraw(); }; box.appendChild(b); }
  if (window.KThumb) KThumb.init($('abPic'));
  albDraw();
}
function albPage(d) { const n = Math.max(1, Math.ceil(albSt.items.length / 6)); albSt.page = Math.min(n - 1, Math.max(0, albSt.page + d)); albSt.sel = albSt.page * 6; albDraw(); }
let albTok = 0; const albMmC = {}, albInfC = {};
const albInfo = st => albInfC[st] || (albInfC[st] = KData.json('data/' + st + '/play.json?v=40').then(p => p.info, () => { delete albInfC[st]; return {}; }));   // animated items (the Cell Phone, people, animals) name an animation set in stage.json, not a model: play.json has the model to draw
// the size to roll up each item, from the item's volume with the formula the pickup test uses (sim.js engineCatchMm), per object name
async function albMm(st) {
  if (albMmC[st]) return albMmC[st];
  const info = await albInfo(st);
  const o = {}; for (const key in info) { const q = info[key]; o[key] = Math.floor(2000 * Math.cbrt(3 * q.boxvol * q.vol_ratio / 0.1 / (4 * Math.PI))); }
  return albMmC[st] = o;
}
async function albDraw() {
  const A = albSt, n = Math.max(1, Math.ceil(A.items.length / 6)), rows = $('abBtns').children;
  for (let i = 0; i < 6; i++) { const it = A.items[A.page * 6 + i], b = rows[i]; b.style.display = it ? '' : 'none'; if (!it) continue; b.textContent = it.got ? it.label : (KT.group('QUESTION')[0] || '\uFF1F'); b.classList.toggle('sel', A.page * 6 + i === A.sel); b.classList.toggle('no', !it.got); }
  $('abPg').textContent = (A.page + 1) + ' / ' + n; $('abPrev').classList.toggle('off', A.page === 0); $('abNext').classList.toggle('off', A.page >= n - 1);
  const it = A.items[A.sel], tok = ++albTok; $('abDesc').textContent = it && it.got ? it.desc : '';
  if (it && readOpt().sizeroll && A.st !== 'S007') albMm(A.st).then(mm => { const m = mm[it.name]; if (m !== undefined && tok === albTok) $('abDesc').textContent = (it.got ? it.desc + '\n' : '') + '\u2265 ' + KT.fmtSize(m / 10); });   // optional (A167): the size to roll it up
  const cv = $('abPic'); if (window.KThumb && cv) { if (it && it.got) { try { if (!await KThumb.draw(A.st, it.model)) { const q = (await albInfo(A.st))[it.name]; if (q && tok === albTok) await KThumb.draw(A.st, q.anim && q.anim.frames ? q.anim.frames[0] : q.model); } } catch (e) {} } else { const g = cv.getContext('webgl'); if (g) { g.clearColor(0, 0, 0, 0); g.clear(g.COLOR_BUFFER_BIT); } } }
}

// Opening story: played from the original's script tables by intro.js (data/intro.json, A107). The strings are STORY_DEMO1 to 3 (16, 18 and 16 strings: the last two or so are the lines shown during the ending scroll)
let intro = null;
function demo(next) {
  show('sDemo'); KT.setPack(pack);
  const texts = KT.groupN('STORY_DEMO', [0, 16, 18, 16][pack]).map(s => KT.clean(s));
  let over = false; const go = () => { over = true; if (intro) { intro.stop(); intro = null; } try { localStorage.setItem(demoKey(), '1'); } catch (e) {} next(); };
  intro = null; KIntro.play({ pack, canvas: $('dCv'), texts, done: go }).then(p => { if (over) p.stop(); else intro = p; });
  $('dSkip').onclick = () => { if (intro) intro.skip(); else go(); };
}
const demoKey = () => pack === 1 ? 'kam_demo' : 'kam_demo' + pack;   // each pack's story plays once before its first Story stage
const demoSeen = () => { try { return !!localStorage.getItem(demoKey()); } catch (e) { return true; } };

// the King's lines for a stage and mode. [GOAL] is the stage's target (TARGET_ID), [TIME] the mode's time limit from the stage's MIS file
async function brief(i) {
  if (mode === 'story' && i === 0 && !demoSeen() && !qs.get('nodemo')) { demo(() => brief(0)); return; }
  const st = STAGES()[i], nav0 = nav; KT.setPack(pack); plays = plays || {};
  if (!plays[st]) { const t = KLoad.begin('Loading stage data', { expect: 1, now: true }); try { plays[st] = JSON.parse(new TextDecoder().decode(await KLoad.fetchBuf(`data/${st}/play.json?v=40`, (d, n) => t.set(d / n)))); } finally { t.end(); } }
  if (nav !== nav0) return; const p = plays[st];
  const goal = KT.group('TARGET_ID')[i] || '', tl = p.mis.time_limit_n || [], v = { goal };
  let pages;
  if (mode === 'story') { v.time = KT.fmtTime(tl[2] || 300); pages = KT.pages([[KT.group('STORY_INFO')[i]], 'STORY_INFO_COM'], v); }
  else if (mode === 'timeattack' || mode === 'trial') { v.time = KT.fmtTime((mode === 'trial' ? tl[1] : tl[3]) || 240); const ti = KT.group('TIME_INFO'), tc = KT.group('TIME_INFO_COM'); pages = KT.pages([[ti[i * 2], ti[i * 2 + 1]], tc], v); }
  else if (mode === 'exact') { v.size = KT.fmtSize(p.mis.exact_mm / 10); pages = KT.pages([[KT.group('SIZE_INFO')[i]], 'SIZE_INFO_COM'], v); }
  else { const ei = KT.group('ETER_INFO'); pages = KT.pages([[ei[i * 2], ei[i * 2 + 1]], 'ETER_INFO_COM'], v); }
  KSnd.bgm('KD_BGM_02'); show('sKing');   // the King's stage intro plays BGM2 Fugue #7777 (tester, A173)
  const go = () => { if (dlg) dlg.stop(); location.href = `game.html?stage=${st}&mode=${mode}&king=1`; };   // king=1: the King speaks inside the stage before and after the run (A218)
  dlg = KT.dialog($('kDlg'), pages, go); $('kSkip').onclick = go; $('sKing').onclick = e => { if (dlg && e.target !== $('kSkip') && !$('kDlg').contains(e.target)) dlg.next(); };   // a tap anywhere goes on, like the original (FUN_00030600)
}

// Extra stages: the mini-game guide text (EXTRA_GUIDE1 to 3) is the briefing, then START (A158)
async function briefExtra() {
  const st = EXTRA[pack - 1]; KT.setPack(pack);
  // The original shows a picture screen (art ExtEXMNU / EXMN2 / EXMN3 with the guide text in its box and a START button), not the King (reference videos, A211)
  const art = ['ExtEXMNU', 'ExtEXMN2', 'ExtEXMN3'][pack - 1];
  $('xbArt').style.backgroundImage = `url(ui/EXTRA/${art}.png)`;
  $('xbTxt').textContent = (KT.group('EXTRA_GUIDE')[0] || '').replace(/\u3000/g, ' ').replace(/\n \n/g, '\n\n');
  $('xbGo').textContent = (KT.group('EXTRA_BTN')[0] || 'START').replace(/\n/g, ' ');
  show('sXB'); KSnd.bgm('KD_BGM_02');
  $('xbGo').onclick = () => { KSnd.se('KD_SE_common_00'); location.href = `game.html?stage=${st}&mode=extra&king=1`; };
  $('xbBack').onclick = () => { KSnd.se('KD_SE_common_02'); stageScreen(); };
}

(async function () {
  KLang.dom(document.body); document.documentElement.lang = KT.lang; KT.fit($('box')); await KT.load();
  if (KT.lang === 'ja') { $('tLogo').style.display = 'none'; $('tLogoJa').style.display = 'block'; $('tPort').style.display = 'block'; }
  if (KT.lang === 'ko') { const L = $('tLogo').children; L[0].style.cssText = 'left:66px;top:4px;width:118px;height:92px;background-image:url(art/nonny/KO.png)'; L[1].style.left = '173px'; L[2].style.left = '254px'; }   // Nonny's Korean lettering
  $('tLang').textContent = KT.LANGS.find(x => x[0] === KT.lang)[1] + ' \u25B8'; $('tLang').onclick = e => { e.stopPropagation(); KT.nextLang(); location.reload(); };
  if (qs.get('screen')) KSnd.bgm('KD_BGM_00'); if (qs.get('screen') === 'pack') packScreen(); else if (qs.get('screen') === 'stage') stageScreen(); else if (qs.get('screen') === 'mode') modeScreen(); else if (qs.get('screen') === 'demo') demo(stageScreen); else logo();
})();

// gamepad (A200, pad.js): D-pad or left stick moves between the buttons, A picks, B goes back
if (window.KPad) {
  KPad.navRoot(() => document.querySelector('.scr.on'));
  KPad.on('menuback', () => { const r = document.querySelector('.scr.on'); const b = r && [...r.querySelectorAll('[id$="Back"], .back')].find(e => e.offsetParent !== null); if (b) b.click(); });
}
