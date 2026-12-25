// Web Audio for the port. Files are the game's own CAF audio converted to AAC (.m4a, see ASSUMPTIONS A34, A68, P23).
// The context can only start after a tap or key press, so everything waits for the first gesture.
(function (root) {
  const BASE = 'audio/';
  let ctx = null, master = null, bgmGain = null, seGain = null, muted = false, started = false, bgmNodes = [], bgmTg = null, wantBgm = null;
  const buf = new Map(), pending = new Map(); let bgmCall = 0;
  try { muted = localStorage.getItem('kmute') === '1'; } catch (e) { }
  function ensure() {
    if (ctx) return ctx;
    const AC = root.AudioContext || root.webkitAudioContext; if (!AC) return null;
    // iOS 17+: Web Audio is 'ambient' by default and the ring/silent switch mutes it. 'playback' ignores the switch, like a video does (A185: the player taps Start to opt in, the sound setting still mutes). Older browsers have no audioSession and skip this
    try { if (root.navigator && root.navigator.audioSession) root.navigator.audioSession.type = 'playback'; } catch (e) { }
    ctx = new AC(); master = ctx.createGain(); master.gain.value = muted ? 0 : 1; master.connect(ctx.destination);
    bgmGain = ctx.createGain(); bgmGain.gain.value = 0.55; bgmGain.connect(master); seGain = ctx.createGain(); seGain.gain.value = 0.9; seGain.connect(master);
    // where the browser lets a page play at once (the page before it was tapped), the music does not wait for the next key or tap (Nonny 2026-12-23: 2 seconds late after the results, A260)
    ctx.onstatechange = () => settle(); setTimeout(settle, 0); return ctx;
  }
  // The shortest sounds (under 0.2 s) are plain WAV: Firefox on Android gave no sound for the 0.1 s Pac-Man dot sounds as AAC (tester 2026-12-19, A224)
  const WAVS = new Set(['galaga_21', 'KD_SE_oujih_00', 's11', 's12', 'KD_SE_common_00', 'KD_SE_common_02', 'KD_SE_game_02', 'galaga_04']);
  function load(name) {
    const E1 = WAVS.has(name) ? '.wav' : '.m4a', E2 = WAVS.has(name) ? '.m4a' : '.wav';
    if (buf.has(name)) return Promise.resolve(buf.get(name)); if (pending.has(name)) return pending.get(name);
    // imported from the player's IPA: the original CAF file, decoded here (imp/audio_caf.js), no browser codec needed
    const caf = () => cafLib().then(() => root.KData.buf(BASE + name + '.caf')).then(a => { const c = root.KImp_caf.decodeCaf(new Uint8Array(a)), b = ctx.createBuffer(c.channels, c.frames, c.sampleRate); for (let k = 0; k < c.channels; k++) b.copyToChannel(c.data[k], k); buf.set(name, b); return b; }).catch(() => null);
    const D = root.KData, web = () => (D ? D.ready.then(() => D.buf(BASE + name + E1).catch(() => D.buf(BASE + name + E2))) : fetch(BASE + name + E1).then(r => r.ok ? r : fetch(BASE + name + E2)).then(r => { if (!r.ok) throw new Error(name); return r.arrayBuffer(); }))   // everything is AAC now (A68); the .wav is only a fallback
      .then(a => new Promise((ok, no) => ctx.decodeAudioData(a, ok, no))).then(b => { buf.set(name, b); return b; }).catch(() => null);
    const p = D ? D.ready.then(() => D.has(BASE + name + '.caf') ? caf() : D.imported ? null : web()) : web();
    pending.set(name, p); p.then(b => { if (!b) setTimeout(() => { if (pending.get(name) === p) pending.delete(name); }, 4000); }); return p;   // a failed download is tried again the next time, not silent for good (A268)
  }
  const PLAIN = new Set(['BGM_ST04', 'BGM_ST17', 'KD_BGM_00', 'KD_BGM_01', 'KD_BGM_05', 'KD_BGM_06']);   // music in one piece; the rest is an intro (_A) and a loop (_B)
  // The long menu tracks (3 and 4.5 minutes) are streamed: decoding a whole one took seconds on every page before its first note (A260). Not for imported data (CAF), and if the browser refuses the element, the old way
  const LONG = new Set(['KD_BGM_01', 'KD_BGM_05']), els = new Map();
  function streamOf(stem) { const D = root.KData; if (!LONG.has(stem) || typeof Audio === 'undefined' || els.get(stem) === null || (D && D.imported)) return null; let e = els.get(stem); if (!e) { const el = new Audio(BASE + stem + '.m4a'); el.loop = true; el.preload = 'auto'; try { e = { el, node: ctx.createMediaElementSource(el) }; } catch (x) { els.set(stem, null); return null; } els.set(stem, e); } return e; }
  let cafP = null;
  function cafLib() { return root.KImp_caf ? Promise.resolve() : cafP || (cafP = new Promise((ok, no) => { const s = root.document.createElement('script'); s.src = 'imp/audio_caf.js?v=1'; s.onload = ok; s.onerror = no; root.document.head.appendChild(s); })); }
  // Cutting a source in the middle of a sample made a short odd tone (tester 2026-12-09, A173): the track gain ramps to zero over 0.15 s and the sources stop after that
  function dropBgm() { const ns = bgmNodes, tg = bgmTg; bgmNodes = []; bgmTg = null; if (!ns.length) return; if (tg && ctx) { try { const t = ctx.currentTime; tg.gain.cancelScheduledValues(t); tg.gain.setValueAtTime(tg.gain.value, t); tg.gain.linearRampToValueAtTime(0, t + 0.15); } catch (e) { } setTimeout(() => { for (const n of ns) { try { n.stop(); } catch (e) { } } }, 200); } else for (const n of ns) { try { n.stop(); } catch (e) { } } }
  function stopBgm() { dropBgm(); wantBgm = null; }
  // intro (A) once, then the loop (B), scheduled back to back so there is no gap
  async function bgm(stem) {
    if (wantBgm === stem && bgmNodes.length) return;   // already playing: do not restart on every screen
    wantBgm = stem; if (!ensure()) return;   // the context can be made and can decode before the first tap (it stays suspended), so the music is ready the moment the tap unlocks it
    // The intro is short (2 to 15 s) and the loop is long: Firefox on an Android tablet takes 4 to 5 s to decode a loop, and nothing played until both were ready (tester 2026-12-19, A224). The intro now starts as soon as it is there and the loop is hung on its end; a loop that comes too late starts at once
    const sm = streamOf(stem);
    if (sm) { if (!started) return; const c0 = ++bgmCall; dropBgm(); const g = ctx.createGain(); g.connect(bgmGain); sm.node.disconnect(); sm.node.connect(g); try { sm.el.currentTime = 0; } catch (e) { } const n = { stop() { if (sm.cur === n) sm.el.pause(); } }; sm.cur = n; bgmNodes.push(n); bgmTg = g; try { await sm.el.play(); return; } catch (e) { if (wantBgm !== stem || c0 !== bgmCall) return; els.set(stem, null); bgmNodes = []; bgmTg = null; } }
    const call = ++bgmCall, plain = PLAIN.has(stem), pb = plain ? load(stem) : load(stem + '_B'), a = plain ? null : await load(stem + '_A'), live = () => started && wantBgm === stem && call === bgmCall; let tg = null, t = 0;
    const open = () => { dropBgm(); tg = ctx.createGain(); tg.connect(bgmGain); bgmTg = tg; t = ctx.currentTime + 0.05; }, intro = () => { const s = ctx.createBufferSource(); s.buffer = a; s.connect(tg); s.start(t); bgmNodes.push(s); t += a.duration; };
    if (a && live()) { open(); intro(); }
    const b = await pb || (a ? null : await load(stem)); if (!live() || !b) return;   // a plain file loops by itself
    if (!tg) { open(); if (a) intro(); }
    t = Math.max(t, ctx.currentTime + 0.02);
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
  // The King's voice: game_21 runs while his text is being written and stops with the last letter (the text writer FUN_0003fa9c plays and stops sound 3, A247)
  let talkOn = false, talkSrc = null, talkWant = false;
  async function talk(on) {
    on = talkWant = !!on; if (on === talkOn) return; talkOn = on; if (!on) { if (talkSrc) { try { talkSrc.stop(); } catch (e) { } talkSrc = null; } return; }
    if (!started || !ensure()) { talkOn = false; return; } const b = await load('KD_SE_game_21'); if (!b || !talkOn || talkSrc) return; talkSrc = ctx.createBufferSource(); talkSrc.buffer = b; talkSrc.loop = true; talkSrc.connect(seGain); talkSrc.start();
  }
  // iOS Safari only unlocks audio from 'touchend' or 'click' (not touchstart or pointerdown) and can re-suspend or 'interrupt' the context, so every gesture tries to resume it until it reports running,
  // and a silent buffer is played in the same gesture. Only then are the pending music and effects started (A125, tester: music and sounds started late on iPad Safari and Firefox on Android)
  function start() {
    if (started && ctx && ctx.state === 'running') return; if (!ensure()) return;
    if (ctx.state !== 'running') { try { const r = ctx.resume(); if (r && r.then) r.then(settle, () => { }); } catch (e) { } try { const b = ctx.createBuffer(1, 1, 22050), n = ctx.createBufferSource(); n.buffer = b; n.connect(ctx.destination); n.start(0); } catch (e) { } }
    settle();
  }
  function settle() { if (started || !ctx || ctx.state !== 'running') return; started = true; hidePrompt(); if (wantBgm) bgm(wantBgm); if (talkWant) talk(true); for (const [n, v, t] of pendingSe.splice(0)) if (Date.now() - t < 8000) se(n, v); }
  // iOS Safari only unlocks audio from a touchend or click, and a finger held on the stick never ends. If nothing has unlocked it after a moment, a small button asks for one tap (tester 2026-11-27: Safari music and effects start late)
  let prompt = null, promptTimer = null;
  function hidePrompt() { if (promptTimer) { clearTimeout(promptTimer); promptTimer = null; } if (prompt) { prompt.remove(); prompt = null; } }
  function showPrompt() {
    promptTimer = null; if (started || muted || prompt || !root.document || !root.document.body) return;
    prompt = root.document.createElement('button'); prompt.className = 'sndTap'; prompt.textContent = root.KLang ? root.KLang.tr('Tap for sound') : 'Tap for sound';
    prompt.style.cssText = 'position:fixed;left:50%;top:62px;transform:translateX(-50%);z-index:99;padding:8px 14px;border-radius:16px;border:0;background:rgba(0,0,0,.65);color:#fff;font:600 14px system-ui,sans-serif';
    prompt.addEventListener('click', start); root.document.body.appendChild(prompt);
  }
  if (root.document && root.addEventListener) root.addEventListener('load', () => { promptTimer = setTimeout(showPrompt, 1500); });
  function setMuted(m) { muted = !!m; try { localStorage.setItem('kmute', muted ? '1' : '0'); } catch (e) { } if (master) master.gain.value = muted ? 0 : 1; }
  for (const ev of ['pointerdown', 'pointerup', 'keydown', 'touchstart', 'touchend', 'click', 'mousedown']) root.addEventListener(ev, start, { passive: true });
  // leaving the page (a stage starts with location.href): stop the music and suspend the context at once, so the menu music cannot go on under the stage on iOS Safari, which keeps the old page alive for a moment or in its back-forward cache (tester 2026-11-27, A168). Coming back restarts what was wanted
  root.addEventListener('pagehide', () => { for (const n of bgmNodes) { try { n.stop(); } catch (e) { } } bgmNodes = []; try { if (ctx && ctx.state === 'running') ctx.suspend(); } catch (e) { } started = false; });
  root.addEventListener('pageshow', e => { if (e.persisted) start(); });
  if (root.document) root.document.addEventListener('visibilitychange', () => { if (!root.document.hidden && ctx && ctx.state !== 'running') { started = false; start(); } });
  root.KSnd = { bgm, talk, preBgm: ns => { if (ensure()) (async () => { for (const n of ns) { if (streamOf(n)) continue; if (PLAIN.has(n)) await load(n); else { await load(n + '_A'); await load(n + '_B'); } } })(); }, stopBgm, stopJingles, se, start, setMuted, isMuted: () => muted, preload: names => { if (ensure()) names.forEach(load); } };
})(typeof window !== 'undefined' ? window : globalThis);
