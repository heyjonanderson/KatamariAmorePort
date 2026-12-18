// Web Audio for the port. Files are the game's own CAF audio converted to AAC (.m4a, see ASSUMPTIONS A34, A68, P23).
// The context can only start after a tap or key press, so everything waits for the first gesture.
(function (root) {
  const BASE = 'audio/';
  let ctx = null, master = null, bgmGain = null, seGain = null, muted = false, started = false, bgmNodes = [], bgmTg = null, wantBgm = null;
  const buf = new Map(), pending = new Map();
  try { muted = localStorage.getItem('kmute') === '1'; } catch (e) { }
  function ensure() {
    if (ctx) return ctx;
    const AC = root.AudioContext || root.webkitAudioContext; if (!AC) return null;
    // iOS 17+: Web Audio is 'ambient' by default and the ring/silent switch mutes it. 'playback' ignores the switch, like a video does (A185: the player taps Start to opt in, the sound setting still mutes). Older browsers have no audioSession and skip this
    try { if (root.navigator && root.navigator.audioSession) root.navigator.audioSession.type = 'playback'; } catch (e) { }
    ctx = new AC(); master = ctx.createGain(); master.gain.value = muted ? 0 : 1; master.connect(ctx.destination);
    bgmGain = ctx.createGain(); bgmGain.gain.value = 0.55; bgmGain.connect(master); seGain = ctx.createGain(); seGain.gain.value = 0.9; seGain.connect(master);
    return ctx;
  }
  function load(name) {
    if (buf.has(name)) return Promise.resolve(buf.get(name)); if (pending.has(name)) return pending.get(name);
    const D = root.KData, p = (D ? D.ready.then(() => D.buf(BASE + name + '.m4a').catch(() => D.buf(BASE + name + '.wav'))) : fetch(BASE + name + '.m4a').then(r => r.ok ? r : fetch(BASE + name + '.wav')).then(r => { if (!r.ok) throw new Error(name); return r.arrayBuffer(); }))   // everything is AAC now (A68); the .wav is only a fallback
      .then(a => new Promise((ok, no) => ctx.decodeAudioData(a, ok, no))).then(b => { buf.set(name, b); return b; }).catch(() => null);
    pending.set(name, p); return p;
  }
  // Cutting a source in the middle of a sample made a short odd tone (tester 2026-12-09, A173): the track gain ramps to zero over 0.15 s and the sources stop after that
  function dropBgm() { const ns = bgmNodes, tg = bgmTg; bgmNodes = []; bgmTg = null; if (!ns.length) return; if (tg && ctx) { try { const t = ctx.currentTime; tg.gain.cancelScheduledValues(t); tg.gain.setValueAtTime(tg.gain.value, t); tg.gain.linearRampToValueAtTime(0, t + 0.15); } catch (e) { } setTimeout(() => { for (const n of ns) { try { n.stop(); } catch (e) { } } }, 200); } else for (const n of ns) { try { n.stop(); } catch (e) { } } }
  function stopBgm() { dropBgm(); wantBgm = null; }
  // intro (A) once, then the loop (B), scheduled back to back so there is no gap
  async function bgm(stem) {
    if (wantBgm === stem && bgmNodes.length) return;   // already playing: do not restart on every screen
    wantBgm = stem; if (!ensure()) return;   // the context can be made and can decode before the first tap (it stays suspended), so the music is ready the moment the tap unlocks it
    let [a, b] = await Promise.all([load(stem + '_A'), load(stem + '_B')]); if (!b) { a = null; b = await load(stem); }   // a plain file loops by itself
    if (!started || wantBgm !== stem || !b) return;
    dropBgm(); const tg = ctx.createGain(); tg.connect(bgmGain); bgmTg = tg;
    const t0 = ctx.currentTime + 0.05; let t = t0;
    if (a) { const s = ctx.createBufferSource(); s.buffer = a; s.connect(tg); s.start(t); bgmNodes.push(s); t += a.duration; }
    const l = ctx.createBufferSource(); l.buffer = b; l.loop = true; l.connect(tg); l.start(t); bgmNodes.push(l);
  }
  const jingleSrc = new Set();
  function stopJingles() { for (const n of jingleSrc) { try { n.stop(); } catch (e) { } } jingleSrc.clear(); for (let i = pendingSe.length - 1; i >= 0; i--) if (JINGLES.has(pendingSe[i][0])) pendingSe.splice(i, 1); }
  let lastSe = {};
  const JINGLES = new Set(['s00', 'galaga_11', 'galaga_13', 'galaga_20']), pendingSe = [];
  async function se(name, vol) {
    if (!started && JINGLES.has(name)) { for (let i = pendingSe.length - 1; i >= 0; i--) if (JINGLES.has(pendingSe[i][0])) pendingSe.splice(i, 1); pendingSe.push([name, vol, Date.now()]); return; }   // one waiting jingle only: restarts before the first tap used to queue one copy each and all of them played at the tap (tester 2026-12-16: the Galaga theme several times at once, A183)   // the stage start jingles are not lost when the first tap comes late (testers 2026-12-04 and 12-07: Pac-Man and Galaga)
    if (!started || !ensure()) return; const now = ctx.currentTime; if (lastSe[name] && now - lastSe[name] < 0.06) return; lastSe[name] = now;
    const b = await load(name); if (!b) return; const s = ctx.createBufferSource(); s.buffer = b;
    if (JINGLES.has(name)) { stopJingles(); jingleSrc.add(s); s.onended = () => jingleSrc.delete(s); }   // a stage jingle replaces the one still playing, so restarts and new waves never stack them (A183)
    if (vol !== undefined && vol !== 1) { const g = ctx.createGain(); g.gain.value = vol; s.connect(g); g.connect(seGain); } else s.connect(seGain); s.start();
  }
  // iOS Safari only unlocks audio from 'touchend' or 'click' (not touchstart or pointerdown) and can re-suspend or 'interrupt' the context, so every gesture tries to resume it until it reports running,
  // and a silent buffer is played in the same gesture. Only then are the pending music and effects started (A125, tester: music and sounds started late on iPad Safari and Firefox on Android)
  function start() {
    if (!ensure()) return;
    if (ctx.state !== 'running') { try { const r = ctx.resume(); if (r && r.then) r.then(settle, () => { }); } catch (e) { } try { const b = ctx.createBuffer(1, 1, 22050), n = ctx.createBufferSource(); n.buffer = b; n.connect(ctx.destination); n.start(0); } catch (e) { } }
    settle();
  }
  function settle() { if (started || !ctx || ctx.state !== 'running') return; started = true; hidePrompt(); if (wantBgm) bgm(wantBgm); for (const [n, v, t] of pendingSe.splice(0)) if (Date.now() - t < 8000) se(n, v); }
  // iOS Safari only unlocks audio from a touchend or click, and a finger held on the stick never ends. If nothing has unlocked it after a moment, a small button asks for one tap (tester 2026-11-27: Safari music and effects start late)
  let prompt = null, promptTimer = null;
  function hidePrompt() { if (promptTimer) { clearTimeout(promptTimer); promptTimer = null; } if (prompt) { prompt.remove(); prompt = null; } }
  function showPrompt() {
    promptTimer = null; if (started || muted || prompt || !root.document || !root.document.body) return;
    prompt = root.document.createElement('button'); prompt.textContent = 'Tap for sound';
    prompt.style.cssText = 'position:fixed;left:50%;top:10px;transform:translateX(-50%);z-index:99;padding:8px 14px;border-radius:16px;border:0;background:rgba(0,0,0,.65);color:#fff;font:600 14px system-ui,sans-serif';
    prompt.addEventListener('click', start); root.document.body.appendChild(prompt);
  }
  if (root.document && root.addEventListener) root.addEventListener('load', () => { promptTimer = setTimeout(showPrompt, 1500); });
  function setMuted(m) { muted = !!m; try { localStorage.setItem('kmute', muted ? '1' : '0'); } catch (e) { } if (master) master.gain.value = muted ? 0 : 1; }
  for (const ev of ['pointerdown', 'pointerup', 'keydown', 'touchstart', 'touchend', 'click', 'mousedown']) root.addEventListener(ev, start, { passive: true });
  // leaving the page (a stage starts with location.href): stop the music and suspend the context at once, so the menu music cannot go on under the stage on iOS Safari, which keeps the old page alive for a moment or in its back-forward cache (tester 2026-11-27, A168). Coming back restarts what was wanted
  root.addEventListener('pagehide', () => { for (const n of bgmNodes) { try { n.stop(); } catch (e) { } } bgmNodes = []; try { if (ctx && ctx.state === 'running') ctx.suspend(); } catch (e) { } started = false; });
  root.addEventListener('pageshow', e => { if (e.persisted) start(); });
  if (root.document) root.document.addEventListener('visibilitychange', () => { if (!root.document.hidden && ctx && ctx.state !== 'running') { started = false; start(); } });
  root.KSnd = { bgm, stopBgm, stopJingles, se, start, setMuted, isMuted: () => muted, preload: names => { if (ensure()) names.forEach(load); } };
})(typeof window !== 'undefined' ? window : globalThis);
