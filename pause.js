// The pause menu (A251). Look and flow of the original's: the dark screen, the red pause tab, the glossy blue buttons with a numbered katamari, a question on a pale blue card (South American Ruins Exact Size video, 3:59).
// The original's entries are Stop with this size, Controls, Restart, and To the Prince's Asteroid; the rest is the port's (owner 2026-12-23). Loaded after game.js and shares its names
const PM = (() => {
  const el = (tag, cls, txt) => { const e = document.createElement(tag); if (cls) e.className = cls; if (txt !== undefined) e.textContent = txt; return e; }, root = $('pause'), NS = 'http://www.w3.org/2000/svg';
  const click = n => KSnd.se(n || 'KD_SE_common_00'), back = () => click('KD_SE_common_02');
  // ---- the settings, by page: [option, name, hint, inverted]. light and tex step through their values
  const PAGES = [
    ['Rolling', [['climbfast', 'Climb faster'], ['climb', 'Climb straight up', 'No sliding sideways on walls'], ['refill', 'Dash refills', 'When you stop dashing'], ['dashinf', 'Endless dash'], ['nocrumble', 'Nothing falls off', 'When you crash'], ['convfast', 'Objects sink in faster'], ['minute', 'Extra minute', 'From the next restart'], ['settle', 'Calm start', 'No drop or bounce on big stages'], ['royalwarp', 'Royal Warp', 'The King says sorry when you fall off']]],
    ['View', [['wide', 'Wide view'], ['far', 'See far', 'Nothing disappears in the distance'], ['light', 'Lighting'], ['tex', 'Textures'], ['ballflat', 'Flat light on the ball'], ['cutout', 'See-through view', 'When something blocks the ball'], ['cutbig', 'Bigger see-through circle']]],
    ['Screen', [['pickleft', 'Last object at bottom left'], ['bkclock', 'Katamari Damacy clock', 'The hand turns once a minute'], ['modetext', 'Mode text', 'Under the size'], ['perfect', 'Easier Perfect', 'Exact Size within 1 percent'], ['sizeroll', 'Sizes in the Collection', 'How big to be to roll it up']]],
    ['Controls', [['kbsmooth', 'Smooth keyboard steering'], ['keeptouch', 'Always show touch buttons']]],
    ['Sound', [['sound', 'Sound'], ['quiet', 'Repeating object sounds', '', true]]],
    ['Extras', [['gatepass', 'Open gateways', 'Space Colony'], ['pachud', 'Dots left', 'Pac-Man'], ['combo3', 'Combo for any three tricks', 'Kuma']]],
    ['Debug', [['warpbtn', 'Warp button', 'To test Royal Warp']].concat(window.KNOGAME ? [] : [['viewer', 'Viewer', 'Every model and stage, in a new tab']])],
  ];
  const HELP = ['WASD / arrows: roll and steer', 'Shift or Space: dash (tap it a few times, or hold)', 'Q or E (or the orange button): U-turn', 'R: restart', 'Esc or P: pause', 'Touch: drag on the left side to steer', 'Gamepad: the two sticks are the two sides of the ball, flick both up and down to dash, press both sticks in to turn around, Start pauses'];
  const DIFF = [['amore', 'Amore', 'The original with small fixes and comforts'], ['classic', 'Classic', 'Plays like the original'], ['easy', 'Easy', 'An extra minute, endless dash, and nothing falls off'], ['custom', 'Custom', 'Your own mix']];
  // ---- which set is on: a preset is all its switches with the original look, anything else is Custom, which is kept so it can be picked again
  const current = () => { const n = presetNow(); return n && !SET.light && !SET.filter ? n : 'custom'; };
  const kept = () => { try { return JSON.parse(localStorage.getItem('kam_custom')); } catch (e) { return null; } };
  function keep() { if (current() === 'custom') try { localStorage.setItem('kam_custom', JSON.stringify({ o: Object.fromEntries(PKEYS.map(k => [k, !!OPT[k]])), light: SET.light, filter: SET.filter })); } catch (e) { } }
  function changed() { saveOpt(); saveSet(); applyFilter(); applyOptSim(); }
  function pick(n) { if (n === 'custom') { const c = kept(); if (!c || current() === 'custom') return; for (const k of PKEYS) OPT[k] = !!c.o[k]; SET.light = c.light || 0; SET.filter = c.filter || 0; } else { keep(); applyPreset(n, true); } changed(); }
  // ---- pictures: the cream katamari with the Prince behind it, the scalloped ring of the original's own switches (SYSBTN), drawn so they stay sharp on every screen
  const scallop = (cx, cy, r, n, d) => { let p = ''; for (let i = 0; i <= n * 8; i++) { const a = i / (n * 8) * 2 * Math.PI, q = r + d * Math.cos(n * a); p += (i ? 'L' : 'M') + (cx + q * Math.cos(a)).toFixed(1) + ' ' + (cy + q * Math.sin(a)).toFixed(1); } return p + 'Z'; };
  function svg(w, h, inner, cls) { const s = document.createElementNS(NS, 'svg'); s.setAttribute('viewBox', `0 0 ${w} ${h}`); s.setAttribute('class', cls); s.setAttribute('aria-hidden', 'true'); s.innerHTML = inner; return s; }
  const badge = n => svg(66, 44, `<g fill="#ffd596"><path d="${scallop(44, 22, 19.5, 7, 1.5)}"/><g transform="rotate(14 14 30)"><rect x="3" y="11" width="18" height="9.5" rx="4.6"/><path d="M11.2 11V6.6h1.8V11z"/><circle cx="12.1" cy="6" r="2"/><path d="M9 20h7l1.4 3.4 8.6-3 1 3-10.4 4.2L16 34l4 7-2.6 1.6L12 35l-5.6 7-2.6-1.8L8.6 32z"/></g></g><text x="44" y="30.5" text-anchor="middle">${n}</text>`, 'pmBadge');
  const ring = () => svg(40, 40, `<path class="r" d="${scallop(20, 20, 16, 8, 1.6)}"/><circle class="d" cx="20" cy="20" r="8.5"/>`, 'pmRing');
  // ---- parts
  let stack = [], page = 0, from = {};
  const button = (label, fn, o) => { const b = el('button', 'pmB' + (o && o.cls ? ' ' + o.cls : '')); if (o && o.id) b.id = o.id; if (o && o.n) b.append(badge(o.n)); b.append(el('span', '', label)); b.onclick = fn; return b; };
  const top = title => { const h = el('div', 'pmTop'), b = el('button', 'pmBack'); b.setAttribute('aria-label', tr('Back')); b.id = 'pBack'; b.append(svg(24, 24, '<path d="M9 4 3 9.5 9 15v-3.6h5.2a2.9 2.9 0 0 1 0 5.8H7v3.4h7.4a6.4 6.4 0 0 0 0-12.6H9z" fill="#fff"/>', 'pmBk')); b.onclick = () => { back(); leave(); }; h.append(b); if (title) h.append(el('div', 'pmTitle', tr(title))); return h; };
  const go = s => { click(); const f = root.querySelector('.padfocus'); if (f && stack.length === 1) from.main = f.id; stack.push(s); draw(); };
  function leave() { if (stack.length > 1) { stack.pop(); draw(); } else setPause(false); }
  function sets(big) {   // the four sets, as a list with a line each (Difficulty) or side by side (Port options)
    const box = el('div', big ? 'pmList pmDiff' : 'pmSets'), cur = current();
    for (const [n, name, hint] of DIFF) { const off = n === 'custom' && cur !== 'custom' && !kept(), b = button(tr(name), () => { click(); pick(n); draw(true); }, { id: 'pP' + name, cls: (cur === n ? 'on' : '') + (off ? ' off' : '') }); if (big) b.append(el('small', '', tr(hint))); b.setAttribute('aria-pressed', cur === n); b.disabled = off; box.append(b); }
    return box;
  }
  function row([k, name, hint, inv]) {
    const b = el('button', 'pmRow'), t = el('span', 'pmName', tr(name)); b.id = 'pO_' + k; b.append(t); if (hint) t.append(el('small', '', tr(hint)));
    if (k === 'viewer') { b.append(el('span', 'pmVal', tr('Open'))); b.onclick = () => { click(); window.open('viewer.html', '_blank'); }; return b; }
    if (k === 'light' || k === 'tex') b.append(el('span', 'pmVal', tr(k === 'light' ? LIGHTS[SET.light][0] : FILTERS[SET.filter])));
    else { const on = k === 'sound' ? !KSnd.isMuted() : !!OPT[k] !== !!inv; b.setAttribute('role', 'switch'); b.setAttribute('aria-checked', on); b.append(ring()); }
    b.onclick = () => { if (k === 'light') SET.light = (SET.light + 1) % LIGHTS.length; else if (k === 'tex') SET.filter = (SET.filter + 1) % FILTERS.length; else if (k === 'sound') KSnd.setMuted(!KSnd.isMuted()); else OPT[k] = !OPT[k]; click(); changed(); keep(); draw(true); };
    return b;
  }
  const SCREENS = {
    main() {
      const L = [['Resume', () => { back(); setPause(false); }, 'pResume']];
      if (MODE === 'exact') L.push(['Stop with this size', () => ask('stop'), 'pStop']); if (MODE === 'eternal') L.push(['Stop rolling', () => ask('quit'), 'pQuit']);
      L.push(['Restart', () => ask('restart'), 'pRestart'], ['Difficulty', () => go('difficulty'), 'pDiff'], ['Port options', () => go('options'), 'pOpts'], ['Report a bug', () => go('report'), 'pReport'], ['Back to stage select', () => ask('menu'), 'pMenu']);
      const box = el('div', 'pmList' + (L.length > 6 ? ' many' : '')); L.forEach(([t, f, id], i) => { const b = button(tr(t), f, { n: i + 1, id }); b.style.setProperty('--i', i); box.append(b); }); return [box];
    },
    difficulty: () => [top('Difficulty'), sets(true)],
    options() {
      const h = top(); h.append(sets(false)); const tabs = el('div', 'pmTabs'), P = el('div', 'pmPanel');
      PAGES.forEach(([name], i) => { const b = button(tr(name), () => { if (page !== i) { click(); page = i; draw(); } }, { cls: i === page ? 'on' : '', id: 'pT' + name }); b.setAttribute('aria-pressed', i === page); tabs.append(b); });
      for (const o of PAGES[page][1]) P.append(row(o)); if (PAGES[page][0] === 'Controls') { const u = el('ul', 'pmHelp'); for (const s of HELP) u.append(el('li', '', tr(s))); P.append(u); }
      const body = el('div', 'pmBody'); body.append(tabs, P); return [h, body];
    },
    report() {
      const c = el('div', 'pmCard'), t = el('textarea'), n = el('div', 'pmNote', tr('Copy this and send it to us.')); t.id = 'pText'; t.placeholder = tr('What went wrong?'); t.rows = 4; for (const e of ['keydown', 'keyup', 'keypress']) t.addEventListener(e, x => x.stopPropagation()); const d = el('div', 'pmData', reportText()); n.id = 'pNote';
      const text = () => (t.value.trim() ? t.value.trim() + '\n\n' : '') + reportText();
      const b = button(tr('Copy'), async () => { click(); let ok = false; try { await navigator.clipboard.writeText(text()); ok = true; } catch (e) { const x = el('textarea'); x.value = text(); c.append(x); x.select(); try { ok = document.execCommand('copy'); } catch (e2) { } x.remove(); } n.textContent = ok ? tr('Copied.') + ' ' + tr('Paste it into a message to us.') : tr('Copying did not work here. A screenshot helps too.'); }, { id: 'pCopy', cls: 'mid' });
      c.append(t, d, n, b); return [top('Report a bug'), c];
    },
    ask() {
      const A = ASK[asked], c = el('div', 'pmCard'), r = el('div', 'pmYN'), w = (window.KKo && KText.lang === 'ko' ? KKo.yesno : YESNO[(window.KText && KText.lang) || 'en']) || YESNO.en;
      c.append(el('p', '', A[1]())); r.append(button(w[1], () => { click(); A[2](); }, { id: 'sureYes', cls: 'mid' }), button(w[2], () => { back(); leave(); }, { id: 'sureNo', cls: 'mid' })); c.append(r);
      const h = el('div', 'pmAsk'); h.append(button(tr(A[0]), () => { back(); leave(); }, { cls: 'still' })); return [h, c];
    },
  };
  const Q = i => (window.KText && KText.group('PAUSE_MENU')[i] || YESNO.en[0]).replace(/[&$]/g, '').trim();   // the original's own questions (A93)
  const end = () => { close(); S.won = true; KSnd.stopBgm(); KSnd.se('KD_SE_game_20'); };
  const ASK = { restart: ['Restart', () => Q(3), () => { setPause(false); restartUI(); }], stop: ['Stop with this size', () => Q(1), end], quit: ['Stop rolling', () => Q(2), end], menu: ['Back to stage select', () => tr('Leave this run and pick a stage?'), () => { location.href = 'menu.html?screen=stage&pack=' + PACK + '&mode=' + MODE0; }] };
  let asked = 'restart'; const ask = k => { asked = k; go('ask'); };
  function draw(same) {
    const s = stack[stack.length - 1], old = root.querySelector('.pmPanel'), y = same && old ? old.scrollTop : 0, pf = root.querySelector('.padfocus'), was0 = pf && pf.id;
    root.className = 'pm ' + s + (root.dataset.fresh ? ' in' : ''); delete root.dataset.fresh; const tab = el('div', 'pmTab'); tab.id = 'pTab'; tab.setAttribute('role', 'button'); tab.setAttribute('aria-label', tr('Resume')); tab.append(el('i'), el('i')); tab.onclick = () => { back(); setPause(false); };
    const nodes = SCREENS[s](), was = document.activeElement && root.contains(document.activeElement) ? document.activeElement.id : null; root.replaceChildren(tab, ...nodes); if (y) root.querySelector('.pmPanel').scrollTop = y; if (window.KPad && KPad.focus && (pf || KPad.state.connected)) KPad.focus((same && was0 && $(was0)) || $({ main: from[s] || 'pResume', ask: 'sureNo', report: 'pCopy', options: 'pT' + PAGES[page][0], difficulty: 'pP' + DIFF.find(d => d[0] === current())[1] }[s])); if (same && was && $(was)) $(was).focus({ preventScroll: true });
    size();
  }
  // one unit for everything: the menu is 39 units wide and 33.5 high on a wide screen, 30 by 44 on a tall one
  function size() { const w = innerWidth, h = innerHeight, tall = h > w; root.classList.toggle('tall', tall); root.style.fontSize = Math.max(7, Math.min(28, tall ? w / 30 : w / 39, tall ? h / 44 : h / 33.5)).toFixed(2) + 'px'; }
  addEventListener('resize', () => { if (paused) size(); });
  function open(s) { root.dataset.fresh = 1; from = {}; stack = [s ? 'ask' : 'main']; if (s) asked = s; draw(); root.style.display = 'flex'; document.body.classList.add('paused'); }
  function close() { paused = false; root.style.display = 'none'; root.replaceChildren(); stack = []; document.body.classList.remove('paused'); }
  return { open, close, leave, draw, current, pick, page: n => { page = PAGES.findIndex(p => p[0] === n); if (paused) { stack = ['main', 'options']; draw(); } }, PAGES, get deep() { return stack.length > 1; } };
})();
function setPause(on, s) { if (S && (S.won || lost)) on = false; if (on === paused && !s) return; if (on) { paused = true; PM.open(s); } else PM.close(); }
$('bPause').onclick = () => { KSnd.se('KD_SE_common_00'); setPause(true); };
$('bStop').onclick = () => { if (S && !S.won && !lost) { KSnd.se('KD_SE_common_00'); setPause(true, MODE === 'exact' ? 'stop' : 'quit'); } };   // a visible way to end Exact Size and Eternal (tester), with the same question
document.addEventListener('visibilitychange', () => { if (document.hidden && S && !S.won && !lost) setPause(true); });
addEventListener('keydown', e => {   // the menu with the keyboard: arrows, Enter, Esc
  if (!paused || (e.target && e.target.tagName === 'TEXTAREA')) return; const d = { ArrowUp: [0, -1], ArrowDown: [0, 1], ArrowLeft: [-1, 0], ArrowRight: [1, 0] }[e.code];
  if (d && window.KPad && KPad.nav) { e.preventDefault(); KPad.nav(...d); } else if ((e.code === 'Enter' || e.code === 'Space') && window.KPad && KPad.press) { e.preventDefault(); KPad.press(); }
});
