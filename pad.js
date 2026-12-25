// Gamepad support (A200). One poller for both pages. Layout follows the console games (We Love Katamari and Beautiful Katamari on Xbox, Katamari Damacy REROLL):
//   left stick = the left side of the ball, right stick = the right side: both pushed the same way roll the ball that way, at any angle, one stick turns, opposite sticks spin
//   dash = quickly push the sticks up and down (alternating), also RT or A
//   quick 180 degree turn = press both sticks in (L3 + R3), also LT or B
//   X (Square on PlayStation) = Stop rolling, Stop with this size (Nonny 2026-12-23). Start = pause. In menus: D-pad or left stick moves, A picks, B goes back.
// Standard mapping (Xbox layout) only. On first use the body gets the class noscreen, which hides the touch buttons (game.html).
(function (root) {
  'use strict';
  const DZ = 0.18, st = { lx: 0, ly: 0, rx: 0, ry: 0, l: [0, 0], r: [0, 0], lt: 0, rt: 0, b: [], dash: false, used: 0, connected: false }, handlers = {};
  let prev = [], flips = [], lastSign = 0, dashUntil = 0, navCool = 0, sndTry = 0, navRootFn = null, focusEl = null;
  const dz = v => { const a = Math.abs(v); return a < DZ ? 0 : Math.sign(v) * Math.min(1, (a - DZ) / (1 - DZ)); };
  // a stick as a vector [right, forward], 0 to 1: a round dead zone, full at 0.9, and a direction within 6 degrees of an axis counts as the axis, since no thumb points exactly up (A259)
  const SNAP = 6 * Math.PI / 180, stick = (x, y) => { const m = Math.hypot(x, y); if (m < DZ) return [0, 0]; const k = Math.min(1, (m - DZ) / (0.9 - DZ)), ax = Math.abs(x), ay = Math.abs(y), a = Math.atan2(Math.min(ax, ay), Math.max(ax, ay)), b = a < SNAP ? 0 : (a - SNAP) * (Math.PI / 4) / (Math.PI / 4 - SNAP), q = [Math.sin(b) * k, Math.cos(b) * k]; return [Math.sign(x) * (ax < ay ? q[0] : q[1]), -Math.sign(y) * (ax < ay ? q[1] : q[0])]; };
  const on = (n, f) => { (handlers[n] = handlers[n] || []).push(f); };
  const fire = n => { for (const f of handlers[n] || []) { try { f(); } catch (e) {} } };
  function touchUsed() { if (typeof document !== 'undefined' && document.body) document.body.classList.add('noscreen'); }
  function pick() { const g = navigator.getGamepads ? navigator.getGamepads() : []; for (const p of g) if (p && p.connected) return p; return null; }
  function visible(el) { if (!el || !el.getBoundingClientRect) return false; const r = el.getBoundingClientRect(); if (r.width < 4 || r.height < 4) return false; const cs = getComputedStyle(el); return cs.visibility !== 'hidden' && cs.display !== 'none' && cs.pointerEvents !== 'none' && !el.classList.contains('off') && !el.disabled; }
  function targets(rootEl) { return [...rootEl.querySelectorAll('button, .btn, .tile, .small, .abbtn, .abcir, [data-pad]')].filter(visible); }
  function setFocus(el) { if (focusEl) focusEl.classList.remove('padfocus'); focusEl = el; if (el) { el.classList.add('padfocus'); try { el.dispatchEvent(new MouseEvent('mouseenter')); el.scrollIntoView({ block: 'nearest' }); } catch (e) {} } }
  function move(dx, dy) {
    const rootEl = navRootFn && navRootFn(); if (!rootEl) { setFocus(null); return; }
    const list = targets(rootEl); if (!list.length) return;
    if (!focusEl || !list.includes(focusEl)) { setFocus(list[0]); return; }
    const c = r => [r.left + r.width / 2, r.top + r.height / 2], [fx, fy] = c(focusEl.getBoundingClientRect()); let best = null, bs = 1e9;
    for (const el of list) { if (el === focusEl) continue; const [x, y] = c(el.getBoundingClientRect()), ax = x - fx, ay = y - fy, along = ax * dx + ay * dy; if (along <= 2) continue; const across = Math.abs(ax * dy) + Math.abs(ay * dx), s = along + across * 2; if (s < bs) { bs = s; best = el; } }
    if (best) setFocus(best);
  }
  function press() {
    const rootEl = navRootFn && navRootFn(); if (!rootEl) return;
    const list = targets(rootEl); if (focusEl && list.includes(focusEl)) { focusEl.click(); return; }
    const dlg = [...rootEl.querySelectorAll('.dlg')].find(visible); (dlg || rootEl).click();
  }
  function poll(now) {
    requestAnimationFrame(poll);
    const p = pick(); st.connected = !!p; if (!p) { prev = []; st.l = st.r = [0, 0]; st.lx = st.ly = st.rx = st.ry = st.lt = st.rt = 0; st.dash = st.flip = false; st.b = []; return; }
    const a = p.axes, bt = p.buttons.map(x => (typeof x === 'object' ? x.pressed : x === 1)), val = i => (p.buttons[i] ? p.buttons[i].value || (p.buttons[i].pressed ? 1 : 0) : 0);
    st.lx = dz(a[0] || 0); st.ly = dz(a[1] || 0); st.rx = dz(a[2] || 0); st.ry = dz(a[3] || 0); st.l = stick(a[0] || 0, a[1] || 0); st.r = stick(a[2] || 0, a[3] || 0); st.lt = val(6); st.rt = val(7); st.b = bt;
    const edge = i => bt[i] && !prev[i]; let any = false;
    for (let i = 0; i < bt.length; i++) if (edge(i)) any = true;
    if (any || Math.max(Math.abs(st.lx), Math.abs(st.ly), Math.abs(st.rx), Math.abs(st.ry)) > 0.35) { st.used = now; touchUsed(); }
    if ((any || Math.max(Math.abs(st.lx), Math.abs(st.ly), Math.abs(st.rx), Math.abs(st.ry)) > 0.5) && now > sndTry && root.KSnd && KSnd.start) { sndTry = now + 700; KSnd.start(); }   // any button or stick may start the sound, not only the one that picks things (Tom 2026-12-24, A264)
    // dash gesture: the sticks go up and down in turns, one up while the other is down (the console games' dash). Both sticks moving together do not count: up, down is a brake (Nonny 2026-12-23, A259)
    { const d = st.ry - st.ly, sg = Math.abs(d) > 1 ? Math.sign(d) : 0; if (sg && lastSign && sg !== lastSign) flips.push(now); if (sg) lastSign = sg; }
    flips = flips.filter(t => now - t < 600); if (flips.length >= 2) dashUntil = now + 450;
    st.dash = now < dashUntil || val(7) > 0.4 || bt[0];
    st.flip = val(6) > 0.5 || bt[1] || (bt[10] && bt[11]);
    if (edge(9)) fire('start');
    if (edge(1)) fire('back');
    if (edge(8)) fire('select');
    if (edge(2)) fire('x');
    // menus
    const menuMode = !!(navRootFn && navRootFn());
    if (menuMode) {
      if (edge(0)) press();
      const dx = (bt[15] ? 1 : 0) - (bt[14] ? 1 : 0) || (Math.abs(st.lx) > 0.6 ? Math.sign(st.lx) : 0), dy = (bt[13] ? 1 : 0) - (bt[12] ? 1 : 0) || (Math.abs(st.ly) > 0.6 ? Math.sign(st.ly) : 0);
      if ((dx || dy) && now > navCool) { move(dx, dy); navCool = now + (edge(12) || edge(13) || edge(14) || edge(15) ? 220 : 170); }
      if (!bt[12] && !bt[13] && !bt[14] && !bt[15] && Math.abs(st.lx) < 0.4 && Math.abs(st.ly) < 0.4) navCool = 0;
      if (edge(1)) fire('menuback');
    } else setFocus(null);
    prev = bt;
  }
  root.KPad = { state: st, on, navRoot: f => { navRootFn = f; }, start() { if (!root.__kpadLoop) { root.__kpadLoop = true; requestAnimationFrame(poll); } }, touchUsed, nav: move, press, focus: setFocus };
  KPad.start();
})(typeof window !== 'undefined' ? window : globalThis);
