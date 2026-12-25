var KSnd = window.KSnd || { bgm() {}, stopBgm() {}, se() {}, start() {}, setMuted() {}, isMuted: () => false };   // audio.js is optional (tests run without it)
'use strict';
// Katamari Amore web port: playable stage. Rendering only; all rules are in sim.js (see ASSUMPTIONS.md, P entries).
const $ = id => document.getElementById(id), tr = window.KLang ? KLang.tr : (s => s);   // the port's own texts in the chosen language (lang.js)
if (window.KLang) KLang.dom(document.body);
const canvas = $('c');
const gl = canvas.getContext('webgl', { antialias: true, alpha: false });
const qs = new URLSearchParams(location.search);
const OFFSW = (qs.get('off') || '').split(',').map(v => v.trim());   // test switches for the white lines on dash (P16): ?off=lines (speed lines), puffs (dust), echo (zoom echo), btn (dash button hidden but still tappable), or all. Not for play
const OFF = k => OFFSW.includes(k) || OFFSW.includes('all');
const STAGE = qs.get('stage') || 'S001', MODE0 = qs.get('mode') || 'story', TRIAL = MODE0 === 'trial', MODE = TRIAL ? 'timeattack' : MODE0;   // Trial Level (A197): stage 1 Time Attack with the free version's own object sets and the 120 s limit
const STAGE_N = parseInt(STAGE.slice(1), 10), PACK = STAGE_N <= 7 ? 1 : STAGE_N <= 14 ? 2 : 3, LOCAL = (STAGE_N - 1) % 7;   // 7 stage slots per pack: the sixth is the mini-game extra (FUN_00041520: pack digit, stage mod 7)   // story: catch the target; timeattack: biggest in the time limit; eternal: no limit
if (!qs.has('stage') && location.replace) location.replace('menu.html');
const G = { err: [], ready: false, S: null, frames: 0 };
window.__kg = G;   // test hook
window.addEventListener('error', e => G.err.push(String(e.message)));

// ---- mat4, column-major ----
const M = {
  persp(f, a, n, fa) { const t = 1 / Math.tan(f / 2), nf = 1 / (n - fa); return [-t / a,0,0,0,   /* x negated: the game's visual data is left-handed, this flips the picture to match (P20) */ 0,t,0,0, 0,0,(fa + n) * nf,-1, 0,0,2 * fa * n * nf,0]; },
  mul(a, b) { const o = new Array(16); for (let c = 0; c < 4; c++) for (let r = 0; r < 4; r++) { let s = 0; for (let k = 0; k < 4; k++) s += a[k*4+r] * b[c*4+k]; o[c*4+r] = s; } return o; },
  look(e, t, u) { let z = [e[0]-t[0], e[1]-t[1], e[2]-t[2]]; let l = Math.hypot(...z); z = z.map(v => v / l);
    let x = [u[1]*z[2]-u[2]*z[1], u[2]*z[0]-u[0]*z[2], u[0]*z[1]-u[1]*z[0]]; l = Math.hypot(...x); x = x.map(v => v / l);
    const y = [z[1]*x[2]-z[2]*x[1], z[2]*x[0]-z[0]*x[2], z[0]*x[1]-z[1]*x[0]];
    return [x[0],y[0],z[0],0, x[1],y[1],z[1],0, x[2],y[2],z[2],0, -(x[0]*e[0]+x[1]*e[1]+x[2]*e[2]), -(y[0]*e[0]+y[1]*e[1]+y[2]*e[2]), -(z[0]*e[0]+z[1]*e[1]+z[2]*e[2]), 1]; },
  // 3x3 row-major rotation (sim) + translation + uniform scale -> column-major 4x4
  fromR3(R, t, s) { return [R[0]*s,R[3]*s,R[6]*s,0, R[1]*s,R[4]*s,R[7]*s,0, R[2]*s,R[5]*s,R[8]*s,0, t[0],t[1],t[2],1]; },
  I: () => [1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1],
};

// ---- shader (same look as the viewer) ----
function prog(vs, fs) {
  const p = gl.createProgram();
  for (const [ty, src] of [[gl.VERTEX_SHADER, vs], [gl.FRAGMENT_SHADER, fs]]) {
    const s = gl.createShader(ty); gl.shaderSource(s, src); gl.compileShader(s);
    if (!gl.getShaderParameter(s, gl.COMPILE_STATUS)) throw new Error(gl.getShaderInfoLog(s));
    gl.attachShader(p, s);
  }
  gl.linkProgram(p); if (!gl.getProgramParameter(p, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(p));
  return p;
}
const P = prog(`
  attribute vec3 aPos; attribute vec3 aNrm; attribute vec2 aUv;
  uniform mat4 uVP; uniform mat4 uModel; varying vec3 vN; varying vec2 vUv; varying vec4 vClip;
  void main() { gl_Position = uVP * (uModel * vec4(aPos, 1.0)); vClip = gl_Position; vN = mat3(uModel) * aNrm; vUv = aUv; }`,
`
  precision mediump float; varying vec3 vN; varying vec2 vUv; varying vec4 vClip; uniform vec4 uCut; uniform float uAsp; uniform sampler2D uTex; uniform float uUseTex; uniform vec3 uTint; uniform vec3 uLight; uniform float uAlpha; uniform float uFlat;
  void main() {
    vec4 c = uUseTex > 0.5 ? texture2D(uTex, vUv) : vec4(uTint, 1.0);
    if (uCut.z > 0.0 && vClip.w < uCut.w) {   // optional see-through cutout (A167): screen-door fade round the ball for surfaces that are in front of it
      float dd = length((vClip.xy / vClip.w - uCut.xy) * vec2(uAsp, 1.0)), fade = 0.9 * (1.0 - smoothstep(uCut.z * 0.6, uCut.z, dd));
      if (fract(dot(floor(gl_FragCoord.xy), vec2(0.754877666, 0.569840296))) < fade) discard;
    }
    if (c.a < 0.002) discard;   // the engine's alpha test is GL_NOTEQUAL 0 (A117); the rest of the alpha is blended below
    vec3 n = normalize(vN);
    // uLight.z = 1: the engine's fixed-function light. Ambient 0.3 (light) + 0.2 (GL default scene ambient), diffuse 1.0, direction (42, -349, -29) from the binary with y flipped for our y-up frame (A117). Others: my presets
    float l = uLight.z > 0.5 ? min(uLight.x + uLight.y * max(dot(n, normalize(vec3(42.0, 349.0, -29.0))), 0.0), 1.0) : uLight.x + uLight.y * abs(dot(n, normalize(vec3(0.4, 0.8, 0.5))));
    gl_FragColor = vec4(c.rgb * (uFlat > 0.5 ? 1.0 : l), c.a * uAlpha);
  }`);
const L = { pos: gl.getAttribLocation(P, 'aPos'), nrm: gl.getAttribLocation(P, 'aNrm'), uv: gl.getAttribLocation(P, 'aUv'),
  vp: gl.getUniformLocation(P, 'uVP'), model: gl.getUniformLocation(P, 'uModel'),
  tex: gl.getUniformLocation(P, 'uTex'), use: gl.getUniformLocation(P, 'uUseTex'), tint: gl.getUniformLocation(P, 'uTint'), light: gl.getUniformLocation(P, 'uLight'), alpha: gl.getUniformLocation(P, 'uAlpha'), flat: gl.getUniformLocation(P, 'uFlat'), cut: gl.getUniformLocation(P, 'uCut'), asp: gl.getUniformLocation(P, 'uAsp') };

// ---- loading (same data layout as the viewer) ----
const pow2 = n => (n & (n - 1)) === 0;
function loadImage0(url) { return new Promise((res, rej) => { const i = new Image(); i.onload = () => res(i); i.onerror = () => rej(new Error('img ' + url)); i.src = url; }); }
// the one data layer (pack.js): files come from the mounted pack when it has them, from the web otherwise. Without pack.js (tests) it is plain fetch.
const KD = window.KData || { ready: Promise.resolve(), has: () => false, buf: async u => (await fetch(u)).arrayBuffer(), json: async u => (await fetch(u)).json(), img: loadImage0 };
const loadImage = KD.img;
// ---- settings (A67): lighting and texture filtering, kept in localStorage. The original's own values are not in the data, so these are choices, not a copy ----
// Back-face culling (A8, A117): the engine enables GL_CULL_FACE with glFrontFace(GL_CW) (FUN_0000dd90) and the model data agrees: the signed volume of every closed object is negative, i.e. faces are clockwise seen from outside in data axes. The port mirrors x in the projection (P20), so on screen the front faces turn counter-clockwise: default GL front face
// Optional improvements (default off, the original behaviour stays the default). Saved in the browser; changed from the pause menu.
const OPT = (() => { let o = {}; try { o = JSON.parse(localStorage.getItem('kam_opt') || '{}') || {}; } catch (e) {} return o; })();
if (!OPT.mig1222) { OPT.mig1222 = 1; OPT.ballflat = true; }   // the original draws the ball core unlit (Big City Story video nJTY_2nk_MY: the same bright pink on every side while the objects on it are shaded), so it is on once for everybody, Classic included (A225)
if (OPT.far === undefined) OPT.far = true;   // long draw distance is the default: videos of the original show no distance clipping (A173, P4). The switch turns it off.
if (OPT.wide === undefined) { try { if (matchMedia('(pointer: coarse)').matches && Math.min(screen.width, screen.height) < 700) OPT.wide = true; } catch (e) {} }   // wide view is the default on phones (E5); the switch still turns it off
const saveOpt = () => { try { localStorage.setItem('kam_opt', JSON.stringify(OPT)); } catch (e) {} };
// Presets (A195, owner 2026-12-18): Amore is the recommended set (the port's improvements on), Classic is the original unchanged, Easy is Amore plus an extra minute, unlimited dash and no objects shaken off by a crash. Every option stays a switch of its own.
const PHONE = (() => { try { return matchMedia('(pointer: coarse)').matches && Math.min(screen.width, screen.height) < 700; } catch (e) { return false; } })();
// Clock (Nonny 12/18). Classic (the original): the white digit is the whole minutes left, 03 for the first minute of 3, and the hand sweeps slowly from 12 o'clock to the start of the red wedge (295.2 degrees on GiTIMER.png, 0.82 of a turn) over all but the last minute, then the face turns into the red circle and the hand makes one turn a minute. Amore and Easy (like Beautiful Katamari): the digit is the minutes left minus one, and the hand makes one turn every minute.
const CLOCK_WEDGE = 295.2 / 360;
function clockDigit(left, bk) { return left <= 60 ? Math.ceil(left) : Math.ceil(left / 60) - (bk ? 1 : 0); }   // the white digit: seconds in the last minute, else minutes
function clockTurn(el, left, T, bk) { return bk ? (el % 60) / 60 : left <= 60 ? (60 - left) / 60 : Math.min(1, el / Math.max(1, T - 60)) * CLOCK_WEDGE; }   // the hand, in turns from 12 o'clock
const AMORE = { perfect: 1, refill: 1, ballflat: 1, kbsmooth: 0, bkclock: 1, climb: 1, sizeroll: 1, pachud: 1, far: 1, wide: PHONE ? 1 : 0, combo3: 1, modetext: 1, pickleft: 1, royalwarp: 1, settle: 1, gatepass: 1, quiet: 1, climbfast: 1 };
const PRESETS = { amore: ['Amore (recommended)', AMORE], classic: ['Classic (original)', { far: 1, climb: 1, pachud: 1, wide: 0, ballflat: 1 }], easy: ['Easy', Object.assign({}, AMORE, { minute: 1, dashinf: 1, nocrumble: 1 })] };
const PKEYS = ['minute', 'quiet', 'wide', 'climb', 'far', 'cutout', 'cutbig', 'ballflat', 'kbsmooth', 'sizeroll', 'convfast', 'refill', 'perfect', 'pachud', 'dashinf', 'nocrumble', 'combo3', 'modetext', 'pickleft', 'royalwarp', 'settle', 'bkclock', 'gatepass', 'climbfast'];
function applyPreset(name, alsoLook) { const set = PRESETS[name][1]; for (const k of PKEYS) OPT[k] = !!set[k]; if (alsoLook) { SET.light = 0; SET.filter = 0; } }
const presetNow = () => Object.keys(PRESETS).find(n => PKEYS.every(k => !!OPT[k] === !!PRESETS[n][1][k])) || null;
try { if (localStorage.getItem('kam_opt') === null) { for (const k of PKEYS) OPT[k] = !!AMORE[k]; saveOpt(); } } catch (e) {}   // first visit: the recommended set
if (OPT.gatepass === undefined) { const c = PKEYS.every(k => k === 'gatepass' || !!OPT[k] === !!PRESETS.classic[1][k]); OPT.gatepass = !c; saveOpt(); }   // new switch (A232): on for saved settings, except the Classic set
if (OPT.climbfast === undefined) { const c = PKEYS.every(k => k === 'climbfast' || !!OPT[k] === !!PRESETS.classic[1][k]); OPT.climbfast = !c; if (!c) OPT.quiet = true; saveOpt(); }   // two more (A247): the faster climb, and the repeating object sounds only in Classic (Nonny 2026-12-23)
const VIEWWIDE = new URLSearchParams(location.search).get('view') === 'wide' || !!OPT.wide;   // keeps the 3:2 vertical view angle (33 degrees) on wider windows (A135, not the original)
const CAMSIDE = new URLSearchParams(location.search).get('camside') || '1';   // '2' brings back the two-sided camera ray (A134)
const FARMODE = new URLSearchParams(location.search).get('far') || 'engine';
const CULLMODE = new URLSearchParams(location.search).get('cull') || 'ccw';
const setCull = () => { gl.enable(gl.BLEND); gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);  if (CULLMODE === 'off') gl.disable(gl.CULL_FACE); else { gl.enable(gl.CULL_FACE); gl.cullFace(gl.BACK); gl.frontFace((CULLMODE === 'cw') !== galMirror ? gl.CW : gl.CCW); } };
const LIGHTS = [['Original', 0.5, 1, 1], ['Soft', 0.55, 0.45, 0], ['Flat', 1, 0, 0], ['Strong', 0.3, 0.7, 0]], FILTERS = ['Smooth', 'Sharp', 'Pixel'], SET = { light: 0, filter: 0 }, ALLTEX = [];
try { const s = JSON.parse(localStorage.getItem('kam_set') || '{}'); SET.light = s.lt === 2 ? s.light | 0 : 0; SET.filter = s.filter | 0; } catch (e) {}   // lt 2 = the preset list with Original first; older saved values meant the old list, so they fall back to Original
if (!LIGHTS[SET.light]) SET.light = 0; if (!FILTERS[SET.filter]) SET.filter = 0;
function saveSet() { try { localStorage.setItem('kam_set', JSON.stringify({ light: SET.light, filter: SET.filter, lt: 2 })); } catch (e) {} }
function texFilter(t, mip) {
  gl.bindTexture(gl.TEXTURE_2D, t); const f = SET.filter;
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, f === 2 ? (mip ? gl.NEAREST_MIPMAP_NEAREST : gl.NEAREST) : mip ? gl.LINEAR_MIPMAP_LINEAR : gl.LINEAR);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, f === 0 ? gl.LINEAR : gl.NEAREST);
}
function applyFilter() { for (const q of ALLTEX) texFilter(q.t, q.mip); }
function makeTex(img) {
  const t = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, t);
  gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false);
  gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, img);
  const ok = pow2(img.width) && pow2(img.height);
  if (ok) gl.generateMipmap(gl.TEXTURE_2D);
  const wrap = ok ? gl.REPEAT : gl.CLAMP_TO_EDGE;
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, wrap); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, wrap);
  ALLTEX.push({ t, mip: ok }); texFilter(t, ok);
  return t;
}
const NOLOAD = { step() {}, set() {}, grow() {}, expect() {}, label() {}, end() {} };   // used when load.js is absent (tests)
async function getBuf(url, task, units) {   // units = how much of the progress bar this file is worth; moves as bytes arrive
  if (!window.KLoad || KD.has(url)) return KD.buf(url);
  let sent = 0; const b = await KLoad.fetchBuf(url, (d, t) => { const u = units * d / Math.max(t, 1); task.step(u - sent); sent = u; }); task.step(units - sent); return b;
}
async function loadGroup(stage, tag, task) {
  task = task || NOLOAD; const base = `data/${stage}/`;
  task.grow(5); const man = await KD.json(`${base}${tag}.json?v=13`); task.step(1);
  const blob = await getBuf(`${base}${tag}.bin?v=13`, task, 4);
  const vbo = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, vbo); gl.bufferData(gl.ARRAY_BUFFER, blob, gl.STATIC_DRAW);
  const ibo = gl.createBuffer(); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, ibo); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, blob, gl.STATIC_DRAW);
  const texs = {};
  task.grow(man.tex.length); await Promise.all(man.tex.map(async n => { texs[n] = makeTex(await loadImage(`${base}tex/${n}.png`)); task.step(1); }));
  const mods = {}; for (const m of man.models) mods[m.name] = m;
  return { man, vbo, ibo, texs, mods, blob: tag === 'core' ? blob : null };
}

// ---- the ball: generated UV sphere, procedural texture (PLACEHOLDER B9) ----
function makeBall() {
  const nu = 32, nv = 16, v = [], idx = [];
  for (let j = 0; j <= nv; j++) for (let i = 0; i <= nu; i++) {
    const th = j / nv * Math.PI, ph = i / nu * Math.PI * 2, x = Math.sin(th) * Math.cos(ph), y = Math.cos(th), z = Math.sin(th) * Math.sin(ph);
    v.push(x, y, z, x, y, z, i / nu, j / nv);
  }
  for (let j = 0; j < nv; j++) for (let i = 0; i < nu; i++) { const a = j * (nu + 1) + i, b = a + nu + 1; idx.push(a, b, a + 1, a + 1, b, b + 1); }
  const vbo = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, vbo); const data = new Float32Array(v); gl.bufferData(gl.ARRAY_BUFFER, data, gl.DYNAMIC_DRAW);
  const ibo = gl.createBuffer(); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, ibo); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, new Uint16Array(idx), gl.STATIC_DRAW);
  const c = document.createElement('canvas'); c.width = c.height = 128; const g = c.getContext('2d');
  g.fillStyle = '#2f8ea3'; g.fillRect(0, 0, 128, 128);
  for (let k = 0; k < 14; k++) { g.fillStyle = k % 2 ? '#4fb0c2' : '#216f82'; g.fillRect(Math.random() * 128, Math.random() * 128, 18 + Math.random() * 30, 8 + Math.random() * 18); }
  g.fillStyle = '#9fe0ea'; for (let k = 0; k < 4; k++) g.fillRect(k * 32, 0, 5, 128);
  const nvv = data.length / 8, base = new Float32Array(nvv * 3), dir = new Float32Array(nvv * 3);
  for (let i = 0; i < nvv; i++) for (let k = 0; k < 3; k++) { base[i * 3 + k] = data[i * 8 + k]; dir[i * 3 + k] = data[i * 8 + k]; }
  return { vbo, ibo, n: idx.length, tex: makeTex(c), data, base, dir, mult: new Float32Array(nvv).fill(1), dirty: false };
}
// the real core mesh from GAMEDATA (GiCorM01..21 with GiCorT01..21, one per stage): a faceted ball with a pattern per stage. Scaled so its mean radius is 1 (A69)
function makeBallCore(cg, no) {
  const m = cg.mods['GiCorM' + String(no).padStart(2, '0')] || cg.mods.GiCorM01, sub = m.subs[0], nv = m.nv;
  // half a turn about the side axis: Kuma starts upside down with his face to the player, as in the original's videos (Tom 2026-12-23, A259)
  const data = new Float32Array(cg.blob.slice(m.voff, m.voff + nv * 32)), base = new Float32Array(nv * 3), dir = new Float32Array(nv * 3);
  let rs = 0; for (let i = 0; i < nv; i++) rs += Math.hypot(data[i * 8], data[i * 8 + 1], data[i * 8 + 2]); const rm = rs / nv;
  for (let i = 0; i < nv; i++) { const o = i * 8, x = data[o] / rm, y = -data[o + 1] / rm, z = -data[o + 2] / rm, l = Math.hypot(x, y, z) || 1; data[o + 4] = -data[o + 4]; data[o + 5] = -data[o + 5]; data[o] = base[i * 3] = x; data[o + 1] = base[i * 3 + 1] = y; data[o + 2] = base[i * 3 + 2] = z; dir[i * 3] = x / l; dir[i * 3 + 1] = y / l; dir[i * 3 + 2] = z / l; }
  const vbo = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, vbo); gl.bufferData(gl.ARRAY_BUFFER, data, gl.DYNAMIC_DRAW);
  const ibo = gl.createBuffer(); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, ibo); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, new Uint16Array(cg.blob.slice(sub.off, sub.off + sub.n * 2)), gl.STATIC_DRAW);
  return { vbo, ibo, n: sub.n, tex: cg.texs[sub.tex], data, base, dir, mult: new Float32Array(nv).fill(1), dirty: true };
}

// the ripple model GiFx02 from GAMEDATA: four points at +-50 cm in x and z, normal up, uv 1/64 in from the edges (read with tools/mdl.py)
let ripQ = null;
function makeRippleQuad() {
  const v = new Float32Array([-50,0,-50, 0,1,0, 0.015625,0.984375,  50,0,-50, 0,1,0, 0.984375,0.984375,  50,0,50, 0,1,0, 0.984375,0.015625,  -50,0,50, 0,1,0, 0.015625,0.015625]);
  const vbo = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, vbo); gl.bufferData(gl.ARRAY_BUFFER, v, gl.STATIC_DRAW);
  const ibo = gl.createBuffer(); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, ibo); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, new Uint16Array([0, 1, 2, 0, 2, 3]), gl.STATIC_DRAW);
  return { vbo, ibo, tex: UI.FX2 ? makeTex(UI.FX2) : null };
}
// ---- state ----
let play = null, og = null, mg = null, ou = null, ball = null, S = null;
const CAM_FRAMES = 32;   // frames a camera row change takes (mission struct word 4, FUN_00010d20)
const cam = { yaw: 0, ready: false, idx: 0, trans: 0, far: 800, back: 20, up: 8, ahead: 8, lookUp: 0 }; G.cam = cam; G.ex = () => ({ EX, PAC, GAL });   // test hook
const keys = {};
const pads = { S: null };                    // touch stick: {id, ox, oy, x, y}. One floating stick on the left, like the original (A70)
let touchDash = false, touchFlip = false, lastPick = null;
let last_dt = 0.016, acc = 0, last = 0, prevPos = [0,0,0], prevYaw = 0, lost = false, overN = 0, ouji = { pat: 0, t: 0, hs: 1, hf: 0, ht: 0 };
const UI = {};                                // HUD images


// CATCH_SE = [2, 0, n, 0, every]: n is the catchSeNo, every = repeat interval in frames. requestMonoSe (FUN_00045d88) plays the sound id found in a table at 0x89260:
// one row of four ids per STAGE (global stage index 0 to 20, so S007, S014 and S021 are empty rows), indexed by n. Id 87 and up is KD2_SE_mono_01 and up (id - 86) (A53, A99, A104)
const catchSeFile = (stage, n) => { const N = parseInt(stage.slice(1), 10), row = N <= 6 ? [[1, 2], [3, 4], [5, 6], [7, 8, 9], [10, 11], [12, 13]][N - 1] : N >= 8 && N <= 13 ? [14 + 2 * (N - 8), 15 + 2 * (N - 8)] : N >= 15 && N <= 20 ? [26 + 2 * (N - 15), 27 + 2 * (N - 15)] : []; return row[n] || 0; };   // 0 = no sound
let activeCatch = null, paused = false, talk = false;
// restart builds the whole stage again, which blocks the page for a moment on the big stages, so show the spinner first (A62)
// The prince's two animations, from the binary (0x26eb4 for the one at the ball, 0x33a88 for the portrait in the corner), in 1/4096 of a pose per frame (A253).
// At the ball: walking 1024 (a pose every 4 frames), dash 2048, braking or spinning up a dash 4096; with no input he walks on while the ball still rolls and stands straight when it stops; straight during the quick turn.
// Portrait: walk 2048, idle 1024, dash, spin or brake 4096. A new state starts at its first picture. The video of the original agrees (John's Room time attack: a walk picture every 2 to 3 video frames).
function princeAnim(input) {
  const stop = S.speed < 0.05, hop = S.flipT > 0, hard = S.brake || S.wheelSpin; let sp = hop ? 0 : S.dash ? 2048 : 1024;
  if (hop || (!input && !S.dash && stop)) { ouji.pat = 0; sp = 0; } if (hard) sp = 4096;
  ouji.t += sp; if (ouji.t >= 4096) { ouji.pat = (ouji.pat + (ouji.t >> 12)) % 4; ouji.t &= 4095; }
  const st = hard ? 2 : hop ? 1 : S.dash ? 2 : !input && stop ? 1 : 0;
  if (st !== ouji.hs) { ouji.hs = st; ouji.ht = ouji.hf = 0; } else { ouji.ht += [2048, 1024, 4096][st]; ouji.hf = (ouji.hf + (ouji.ht >> 12)) % 4; ouji.ht &= 4095; }
}
function restartUI(quick) { const t = window.KLoad ? KLoad.begin('Restarting', { now: true }) : NOLOAD; setTimeout(() => { restart(); if (KINGTALK && quick !== true) kinIntro(); t.end(); }, 40); }   // the King talks again after a retry: it is a new scene in the original (Nonny 2026-12-23, A254). The R key is a quick restart without him
function restart() {
  if (kin) kinClose(); kinDone = false; failSnd = false; bad = null; kbF = kbL = 0;   // the rain and thunder of a failed run end with it, also with the R key
  if (KSnd.stopJingles) KSnd.stopJingles();   // a restart is a new scene in the original: the stage jingle of the old run does not play on under the new one (A183)
  S = KSim.create(play, Object.assign(MODE === 'story' ? {} : { noTarget: true }, { set: TRIAL ? 'F' : { story: 'S', timeattack: 'T', exact: 'J', eternal: 'E', extra: 'T' }[MODE] || 'S' }, qs.get('catch') ? { catchMode: qs.get('catch') } : {}, qs.get('cull') === 'off' ? { noCull: true } : {}, qs.get('ceil') === 'off' ? { noCeil: true } : {}, qs.get('hit') === 'sphere' ? { ray: false } : {}, { climbLock: !!OPT.climb })); G.S = S; talk = false; applyOptSim(); if (MODE === 'extra') { S.noWin = true; exInit(); } resShown = false; activeCatch = null; pulse = 0; puffs.length = 0; bang = 0; airT = 0; lastPick = null; if (dlgRes) { dlgRes.stop(); dlgRes = null; } $('res').style.display = 'none';
  for (let i = 0; i < 60; i++) KSim.step(S, { fwd: 0, turn: 0 });   // settle on the floor, same as the bot test
  // P8 (A205): a big ball (S012) was still bouncing after these 60 frames. The original's first frame has the ball at rest (reference video, Port Town story: the ball size does not change over the first 1.6 s), so with the switch on we go on, up to 240 frames, until it has been on the ground and still for 6 frames in a row
  if (OPT.settle) for (let i = 0, still = 0; i < 180 && still < 6; i++) { KSim.step(S, { fwd: 0, turn: 0 }); still = S.grounded && Math.abs(S.vy) < 1e-3 ? still + 1 : 0; }
  KSim.pathReset(S);   // the settle steps above also moved the path followers: they start at the beginning of their curve, on the first run and on every restart (A205)
  S.frame = 0; S.events.length = 0;
  prevPos = S.pos.slice(); prevYaw = S.yaw; prevR = null; cam.yaw = S.yaw; cam.ready = false; echo.on = echo.want = false; lost = false; overN = 0; ouji = { pat: 0, t: 0, hs: 1, hf: 0, ht: 0 }; activeCatch = null; toast = null; warp = null; for (const k in runItems) delete runItems[k]; if (MODE === 'extra' && (EXG === 1 || EXG === 3)) KSnd.stopBgm(); else KSnd.bgm(MODE === 'extra' && EXG === 2 ? 'BGM_ST14' : MODE === 'timeattack' || MODE === 'extra' ? 'BGM_ST00' : 'BGM_ST' + String(parseInt(STAGE.slice(1), 10)).padStart(2, '0'));   // time attack plays BGM id 3 (BGM_ST00) on every stage; the other modes use the stage's own track (FUN_0002d244, mode field == 1, A125)
  { const tl = play.mis.time_limit_n || [240, 120, 300, 240, 10000, 10000]; S.timeLimit = { story: tl[2], timeattack: TRIAL ? tl[1] : tl[3], exact: tl[4], eternal: tl[5], extra: tl[1] }[MODE]; if (!(S.timeLimit < 10000)) S.timeLimit = Infinity; else if (OPT.minute && (MODE === 'story' || MODE === 'timeattack')) S.timeLimit += 60; }   // TIME_LIMIT_1: [par, ?, story, time attack, exact, eternal]; 10000 s means no limit (A90)
  if (MODE === 'extra' && EXG === 3) S.timeLimit = Infinity;   // Galaga has no time limit; it ends after stage 3 (tester, A173)
  if (MODE === 'exact') S.goal = play.mis.exact_mm / 10;   // MISSION_DATA_EXT: the exact-size target, in mm (A91)
  $('msg').style.display = 'none'; acc = 0;
  $('bStop').style.display = MODE === 'exact' || MODE === 'eternal' ? 'block' : 'none';   // the result screen hides it; a retry brings it back (tester 2026-12-17, A186)
}

// ---- input ----
// Keyboard (easy mode): forward/back and left/right are mixed into two stick values. Touch: drag on the left half = left stick, right half = right stick.
let kbF = 0, kbL = 0;
let lastKb = 0;   // the last keyboard or touch input, so the gamepad only takes over when it was used after them (A200)
function readInput() {
  const gp = window.KPad && KPad.state;
  if (gp && gp.connected && gp.used > lastKb) {
    // both sticks go to the engine as full vectors, so the ball rolls at any angle (sim readCtrl, OujiCtrl4.cppi). Before, only straight up or down and sideways got through (Nonny 2026-12-23, A259)
    const l = gp.l, r = gp.r, len = v => Math.hypot(v[0], v[1]) * (v[1] < 0 ? -1 : 1);
    return { L: len(l), R: len(r), sticks: [l, r], dash: gp.dash || !!(keys.ShiftLeft || keys.ShiftRight || keys.Space), flip: gp.flip || !!(keys.KeyQ || keys.KeyE) };
  }   // console layout: the sticks are the two sides of the ball (pad.js)
  const dash = !!(keys.ShiftLeft || keys.ShiftRight || keys.Space || touchDash), flip = !!(keys.KeyQ || keys.KeyE || touchFlip);
  const p = pads.S;
  const ctl = qs.get('ctl');
  if (ctl === 'pad' || (p && ctl !== 'tank' && ctl !== 'stick')) {   // the engine's one-pad mapping (sim padSticks, A121), the touch default since A172. ?ctl=tank brings back the old mix
    let r = 0, f = 0;
    if (p) { r = (p.x - p.ox) / padR(); f = -(p.y - p.oy) / padR(); } else { f = (keys.ArrowUp || keys.KeyW ? 1 : 0) - (keys.ArrowDown || keys.KeyS ? 1 : 0); r = ((keys.ArrowRight || keys.KeyD ? 1 : 0) - (keys.ArrowLeft || keys.KeyA ? 1 : 0)) * (f > 0 ? 0.3 : 1); }
    const sk = KSim.padSticks(r, f), cl = v => Math.max(-1, Math.min(1, v)); return { L: cl(sk[0][1]), R: cl(sk[1][1]), pad: [r, f], dash, flip };
  }
  if (ctl === 'stick') {   // ?ctl=stick: one stick vector drives both sticks, the engine's angle rule steers (sim readCtrl, A121). Default stays the tank mix below
    let x = 0, y = 0;
    if (p) { x = (p.x - p.ox) / PAD_R; y = -(p.y - p.oy) / PAD_R; } else { x = (keys.ArrowRight || keys.KeyD ? 1 : 0) - (keys.ArrowLeft || keys.KeyA ? 1 : 0); y = (keys.ArrowUp || keys.KeyW ? 1 : 0) - (keys.ArrowDown || keys.KeyS ? 1 : 0); }
    const m = Math.hypot(x, y); if (m > 1) { x /= m; y /= m; }
    const t = KSim.tank(y, -x * 0.5); return { L: t.L, R: t.R, sx: x, sz: y, dash, flip };   // L and R only feed the HUD and the prince animation
  }
  if (p) {   // one stick: up = forward, sideways = steer, mixed into the two track values the sim wants (same mix as the keyboard)
    let x = (p.x - p.ox) / PAD_R, y = -(p.y - p.oy) / PAD_R; const m = Math.hypot(x, y); if (m > 1) { x /= m; y /= m; }
    const t = KSim.tank(y, -x * (Math.abs(y) > 0.2 ? 0.5 : 1)); return { L: t.L, R: t.R, dash, flip, P: Math.abs(y) > 0.2 ? Math.min(1, Math.abs(y) / 0.85) : undefined };   // P: push strength for the speed curve, kept apart from steering (A75)
  }
  let fwd = (keys.ArrowUp || keys.KeyW ? 1 : 0) - (keys.ArrowDown || keys.KeyS ? 1 : 0);
  let left = (keys.ArrowLeft || keys.KeyA ? 1 : 0) - (keys.ArrowRight || keys.KeyD ? 1 : 0);
  if (OPT.kbsmooth) {   // option (E1, not the original): the keys ramp like a stick (quick to push, slow to let go) and up plus left or right turns a bit faster
    const dt = Math.min(0.1, last_dt || 0.017), ramp = (v, t, up, down) => { const r = (Math.abs(t) > Math.abs(v) || t * v < 0 ? up : down) * dt; return Math.abs(t - v) <= r ? t : v + Math.sign(t - v) * r; };
    kbF = ramp(kbF, fwd, 7, 2.5); kbL = ramp(kbL, left, 8, 4); fwd = kbF; left = kbL;
    const t = KSim.tank(fwd, left * (Math.abs(fwd) > 0.2 ? 0.7 : 1));
    return { L: t.L, R: t.R, dash, flip, P: Math.abs(fwd) > 0.2 ? Math.min(1, Math.abs(fwd)) : undefined };
  }
  const t = KSim.tank(fwd, left * (fwd ? 0.5 : 1));     // while driving, steer gently; standing still, spin
  return { L: t.L, R: t.R, dash, flip, P: fwd ? 1 : undefined };
}
const KBGAME = /^(Arrow|Key[WASDQE]|Shift|Space)/;
window.addEventListener('keydown', e => { if (KBGAME.test(e.code)) { lastKb = performance.now(); if (document.body) document.body.classList.add('noscreen'); } keys[e.code] = true; if (e.code === 'KeyR') restartUI(true); if (e.code === 'KeyP') setPause(!paused); if (e.code === 'Escape') { if (paused) PM.leave(); else setPause(true); } if (e.code === 'KeyM') { KSnd.setMuted(!KSnd.isMuted()); syncSnd(); } if (e.code.startsWith('Arrow') || e.code === 'Space') e.preventDefault(); });
window.addEventListener('keyup', e => { keys[e.code] = false; });
window.addEventListener('blur', () => { for (const k in keys) keys[k] = false; touchDash = touchFlip = false; pads.S = null; });   // the stick too: its release may never arrive (A268)
const PAD_R = 70;   // the old stick modes (?ctl=stick, ?ctl=tank and the keyboard HUD)
const padR = () => Math.max(40, 32 * window.innerWidth / 480);   // the engine's full push is 32 points on a 480 point wide screen (A121); scaled with the screen width, never under 40 px
window.addEventListener('pointerdown', e => { if (e.pointerType === 'touch' || e.pointerType === 'pen') { $('bDash').style.display = 'block'; lastKb = performance.now(); document.body.classList.remove('noscreen'); } }, true);   // a touch screen on a PC (ROG Ally, tablets with a mouse): the media query says fine pointer, so show the dash button on the first touch (tester 2026-12-02)
canvas.addEventListener('pointerdown', e => {
  if (e.clientX > window.innerWidth * 0.62 || pads.S) return;
  pads.S = { id: e.pointerId, ox: e.clientX, oy: e.clientY, x: e.clientX, y: e.clientY }; canvas.setPointerCapture(e.pointerId); G.touched = true; lastKb = performance.now();   // a mouse drag takes over from a connected gamepad too
});
canvas.addEventListener('pointermove', e => { const p = pads.S; if (p && p.id === e.pointerId) { p.x = e.clientX; p.y = e.clientY; } });
const endPad = e => { if (pads.S && pads.S.id === e.pointerId) pads.S = null; };
canvas.addEventListener('pointerup', endPad); canvas.addEventListener('pointercancel', endPad);
$('bAgain').onclick = restartUI;
$('bTurn').addEventListener('pointerdown', e => { touchFlip = true; lastKb = performance.now(); e.stopPropagation(); }); for (const ev of ['pointerup', 'pointercancel', 'pointerleave']) $('bTurn').addEventListener(ev, () => { touchFlip = false; });
if (OFF('btn')) { $('bDash').style.opacity = '0.02'; $('bDash').style.transition = 'none'; }
$('bDash').addEventListener('pointerdown', e => { touchDash = true; lastKb = performance.now(); e.stopPropagation(); }); $('bDash').addEventListener('pointerup', () => { touchDash = false; }); for (const ev of ['pointercancel', 'pointerleave']) $('bDash').addEventListener(ev, () => { touchDash = false; });

// ---- drawing ----
function bindGroup(g) { gl.bindBuffer(gl.ARRAY_BUFFER, g.vbo); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, g.ibo); }
function drawModel(g, m, mat) {
  gl.uniformMatrix4fv(L.model, false, mat);
  gl.vertexAttribPointer(L.pos, 3, gl.FLOAT, false, 32, m.voff); gl.vertexAttribPointer(L.nrm, 3, gl.FLOAT, false, 32, m.voff + 12); gl.vertexAttribPointer(L.uv, 2, gl.FLOAT, false, 32, m.voff + 24);
  for (const s of m.subs) {
    const t = g.texs[s.tex]; gl.uniform1f(L.use, t ? 1 : 0); gl.uniform3f(L.tint, 1, 0, 1);
    if (t) { gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, t); }
    gl.drawElements(gl.TRIANGLES, s.n, gl.UNSIGNED_SHORT, s.off); G.tris += s.n / 3;
  }
}
function objMat(R3, t) { return M.fromR3(R3, t, 1); }
// ---- lumps (A64): the sim lifts the ball over them. The mesh itself stays round: the original draws the core with a rotation matrix only (mDistort is a copy of mLocalWorld, KatamariHit.cppi), so the stretching I had here (A60) was a guess and is gone (A85, A111) ----
let pulse = 0;
const iconCv = document.createElement('canvas'); iconCv.width = iconCv.height = 128; const iconCx = iconCv.getContext('2d');
function drawIcon(now) { if (lastPick) modelIcon(now, lastPick.info, iconCx, [0.6, 0.6, 0.6]); if (kin && kin.target) modelIcon(now, kin.target, $('kinTg').getContext('2d'), [0.97, 0.83, 0.56], kin.dark); if (kin && kin.mini) { kin.mini = false; ballIcon(); } }
// On a ROG Ally in Firefox the frame came out with its ground colour and no object in it (Tom 2026-12-23, A247). The first pictures are read back: when nothing was drawn, or the browser does not let a page read them, thumb.js draws them in a canvas of its own
// On the first Story stage of a session the first pictures there were right and later ones were not (Tom 2026-12-24, video RjDLxl_efSc, A264), so the look goes on: ten pictures in a row, then every 30th. A good picture has the ground colour in its corners and an object in the middle
let iconMode = qs.get('icon') === 'thumb' ? 'thumb' : '', iconBad = 0, iconN = 0, iconBusy = Promise.resolve(), iconWait = 0, thumbCv = null, thumbCv2 = null;
function iconLook(cx, bg) { try { const d = cx.getImageData(0, 0, 128, 128).data; let n = 0; for (let k = 0; k < d.length; k += 4) if (Math.abs(d[k] - bg[0] * 255) + Math.abs(d[k + 1] - bg[1] * 255) + Math.abs(d[k + 2] - bg[2] * 255) > 24) n++; return n; } catch (e) { return -1; } }
function iconGood(cx, bg) { const n = iconLook(cx, bg); if (n <= 40) return false; const d = cx.getImageData(0, 0, 128, 1).data; return [0, 127 * 4].every(k => Math.abs(d[k] - bg[0] * 255) + Math.abs(d[k + 1] - bg[1] * 255) + Math.abs(d[k + 2] - bg[2] * 255) <= 24); }
function thumbIcon(now, i, cx, bg, dark) {
  if (!window.KThumb || iconWait > 2) return; if (!thumbCv) { thumbCv = document.createElement('canvas'); thumbCv.width = thumbCv.height = 128; } if (!KThumb.init(thumbCv)) return; iconWait++;
  iconBusy = iconBusy.then(() => KThumb.draw(STAGE, i.model, now / 1000 * 1.4)).then(ok => { cx.fillStyle = `rgb(${bg.map(v => Math.round(v * 255)).join(',')})`; cx.fillRect(0, 0, 128, 128); if (ok) { if (dark) { const t = thumbCv2 || (thumbCv2 = document.createElement('canvas')); t.width = t.height = 128; const q = t.getContext('2d'); q.drawImage(thumbCv, 0, 0); q.globalCompositeOperation = 'source-in'; q.fillRect(0, 0, 128, 128); cx.drawImage(t, 0, 0); } else cx.drawImage(thumbCv, 0, 0); } }).catch(() => {}).then(() => { iconWait--; });
}
function modelIcon(now, i, iconCx, bg, dark) {   // renders a model into the bottom left 128 px of the canvas, copies it into a small canvas, and the scene is cleared and drawn over it
  if (!og || canvas.width < 128 || canvas.height < 128) return; const m = og.mods[i.model]; if (!m) return; if (iconMode === 'thumb') { thumbIcon(now, i, iconCx, bg, dark); return; }
  gl.enable(gl.SCISSOR_TEST); gl.scissor(0, 0, 128, 128); gl.viewport(0, 0, 128, 128); gl.clearColor(bg[0], bg[1], bg[2], 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT); gl.enable(gl.DEPTH_TEST); setCull();
  if (!iconMode) { iconCx.drawImage(canvas, 0, canvas.height - 128, 128, 128, 0, 0, 128, 128); if (iconLook(iconCx, bg) !== 0) iconMode = 'thumb'; }   // only the ground colour so far: anything else means reading is not allowed here
  const c = [0, 1, 2].map(k => (i.lo[k] + i.hi[k]) / 2), r = 0.5 * Math.hypot(i.hi[0] - i.lo[0], i.hi[1] - i.lo[1], i.hi[2] - i.lo[2]) || 1, a = now / 1000 * 1.4, ca = Math.cos(a), sa = Math.sin(a);
  const Rs = [ca, 0, sa, 0, 1, 0, -sa, 0, ca], t = [-(Rs[0] * c[0] + Rs[1] * c[1] + Rs[2] * c[2]), -(Rs[3] * c[0] + Rs[4] * c[1] + Rs[5] * c[2]), -(Rs[6] * c[0] + Rs[7] * c[1] + Rs[8] * c[2])];
  const vp = M.mul(M.persp(0.5, 1, r * 0.2, r * 10), M.look([0, r * 1.3, r * 3.4], [0, 0, 0], [0, 1, 0]));
  gl.useProgram(P); gl.uniform1f(L.alpha, 1); gl.uniform1f(L.flat, 0); if (dark) gl.uniform3f(L.light, 0, 0, 0); else gl.uniform3f(L.light, LIGHTS[SET.light][1], LIGHTS[SET.light][2], LIGHTS[SET.light][3]); gl.uniformMatrix4fv(L.vp, false, vp); gl.uniform1i(L.tex, 0);
  gl.enableVertexAttribArray(L.pos); gl.enableVertexAttribArray(L.nrm); gl.enableVertexAttribArray(L.uv); bindGroup(og); drawModel(og, m, M.fromR3(Rs, t, 1));
  iconCx.clearRect(0, 0, 128, 128); iconCx.drawImage(canvas, 0, canvas.height - 128, 128, 128, 0, 0, 128, 128); iconN++; if (iconN < 40 || iconBad || iconN % 30 === 0) { if (iconGood(iconCx, bg)) { iconMode = 'gl'; iconBad = 0; } else if (++iconBad > 3) iconMode = 'thumb'; }
  gl.disable(gl.SCISSOR_TEST); gl.viewport(0, 0, canvas.width, canvas.height); { const c = play.mis.clear || [0.55, 0.75, 0.95]; gl.clearColor(c[0], c[1], c[2], 1); } gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);   // the stage's own clear colour (the old fixed sky blue painted over black stages once the target icon showed)
}
// the finished katamari as a small picture for the King's hand on the result screen: the core and everything on it, on a green ground that is then cut out
function ballIcon() {
  if (!og || !ball || !S || canvas.width < 128 || canvas.height < 128) return; const R = S.diam / 2;
  gl.enable(gl.SCISSOR_TEST); gl.scissor(0, 0, 128, 128); gl.viewport(0, 0, 128, 128); gl.clearColor(0, 1, 0, 1); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT); gl.enable(gl.DEPTH_TEST); setCull();
  const vp = M.mul(M.persp(0.5, 1, R * 0.5, R * 30), M.look([0, R * 2.4, R * 7], [0, 0, 0], [0, 1, 0]));
  gl.useProgram(P); gl.uniform1f(L.alpha, 1); gl.uniform1f(L.flat, 0); gl.uniform4f(L.cut, 0, 0, 0, 0); gl.uniform3f(L.light, LIGHTS[SET.light][1], LIGHTS[SET.light][2], LIGHTS[SET.light][3]); gl.uniformMatrix4fv(L.vp, false, vp); gl.uniform1i(L.tex, 0);
  gl.enableVertexAttribArray(L.pos); gl.enableVertexAttribArray(L.nrm); gl.enableVertexAttribArray(L.uv); bindGroup(og);
  for (const o of S.attached) { const m = og.mods[o.model]; if (m) drawModel(og, m, objMat(KSim.mmul(S.R, o.lrot), KSim.mvec(S.R, o.lpos))); }
  drawCore([0, 0, 0]);
  const c = $('rMini').getContext('2d'); c.clearRect(0, 0, 128, 128); c.drawImage(canvas, 0, canvas.height - 128, 128, 128, 0, 0, 128, 128);
  try { const im = c.getImageData(0, 0, 128, 128), d = im.data; for (let i = 0; i < d.length; i += 4) if (d[i + 1] > 150 && d[i] < 90 && d[i + 2] < 90) d[i + 3] = 0; c.putImageData(im, 0, 0); } catch (e) {}
  gl.disable(gl.SCISSOR_TEST); gl.viewport(0, 0, canvas.width, canvas.height); { const q = play.mis.clear || [0.55, 0.75, 0.95]; gl.clearColor(q[0], q[1], q[2], 1); } gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
}
let _sf = null, _sfPlay = null;
function stageFar() {   // optional long draw distance: the stage's whole object spread (diagonal of the box around every object, plus 20%), so no distance clipping is left. The engine clips at the first GRAPHICS far only (A52, A153)
  if (_sfPlay === play) return _sf;
  let lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9]; for (const o of play.objs) for (let k = 0; k < 3; k++) { lo[k] = Math.min(lo[k], o.p[k]); hi[k] = Math.max(hi[k], o.p[k]); }
  _sf = Math.hypot(hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]) * 1.2; _sfPlay = play; return _sf;
}
const eulY = a => KSim.eulerView(0, a * 180 / Math.PI, 0);   // eulerView takes degrees; the mini-game code works in radians (A168)
const GALOLD = qs.get('galcam') === 'old' || !!OPT.galcam_old;   // A186: the old Galaga camera (eye below the floor, rolled 180 degrees: thrown things fell up the screen) stays reachable with ?galcam=old
let galMirror = false;   // Galaga new camera: the picture is mirrored in x to keep the left and right of the old one, so the winding of faces flips
const GALROLL = () => !OPT.galliteral;   // see A164: rolled 180 degrees about the view axis so the player is at the bottom and the formation at the top (`galliteral` in kam_opt keeps the code's (0,1,0) up vector)
const GALCAM_EYE = [0, -100, -200], GALCAM_EYE2 = [0, 100, -200];   // GALCAM_EYE2 (A186): the same spot mirrored above the floor, up vector (0,1,0), x flipped: the same layout on screen, and gravity pulls down the screen   // FUN_0000c578(eye, 0, -100, -200) and FUN_0000c578(target, 0, 0, 0) in FUN_0002918c when selectedMiniGame is 3
// the camera's own numbers change once a sim step (30 a second); the picture is drawn in between, so the last step's numbers are kept and blended in draw(). Without this the quick turn moved up to 21 degrees at once and then stood still (stutter, Nonny 2026-12-22, A242)
let prevR = null, ballR = null;   // the ball's rotation before the last step, and the one to draw now
// The ball turns about 19 degrees a step at normal speed. Drawn as it is, it spins in 30 jumps a second on any screen, so the picture gets the last step's turn only as far as alpha says (A245)
function spinAt(alpha) {
  const R = S.R, P = prevR; if (!P || alpha >= 1) return R; const D = KSim.mmul(R, [P[0], P[3], P[6], P[1], P[4], P[7], P[2], P[5], P[8]]), x = D[7] - D[5], y = D[2] - D[6], z = D[3] - D[1], n = Math.hypot(x, y, z), th = Math.atan2(n, D[0] + D[4] + D[8] - 1); return n < 1e-7 ? R : turned(R, [x / n, y / n, z / n], -(1 - alpha) * th);
}
function turned(R, ax, a) {   // R turned by the angle a about the world axis ax
  const c = Math.cos(a), s = Math.sin(a), t = 1 - c, X = ax[0], Y = ax[1], Z = ax[2]; return KSim.mmul([t * X * X + c, t * X * Y - s * Z, t * X * Z + s * Y, t * X * Y + s * Z, t * Y * Y + c, t * Y * Z - s * X, t * X * Z - s * Y, t * Y * Z + s * X, t * Z * Z + c], R);
}
function camMark() { prevR = S.R.slice ? S.R.slice() : Array.from(S.R); cam.pv = { hop: cam.hop || 0, back: cam.back, up: cam.up, ahead: cam.ahead, lookUp: cam.lookUp }; }
function camInit() {   // gYm_CameraInit: the row for the current size, no transition
  const idx = KSim.cameraRow(S), cp = KSim.cameraParams(S, idx);
  cam.hop = 0; cam.idx = idx; cam.back = cp.back; cam.up = cp.up; cam.ahead = cp.ahead; cam.lookUp = cp.lookUp; cam.far = cp.far; cam.trans = 0; cam.ready = true; camMark();
}
function camStep() {   // once per sim frame. A new row is picked only when the ball outgrows the current row and no move is running (FUN_00029948); the offsets then move linearly over 32 frames (FUN_0002918c), the far plane at once
  cam.hop = S.flipT > 0 ? Math.min(1, (cam.hop || 0) + 0.3) : (cam.hop || 0) * 0.91;   // A220, read from the original's U-turn clip at 30 frames a second: overhead within about 4 frames, held while he is in the air, then down over about a second. The rule in the binary was not found, so this is a fit
  if (echo.on) { echo.x += echo.dx; echo.y += echo.dy; if (--echo.n <= 0) echo.on = false; }
  if (!cam.ready) camInit();
  if (cam.trans > 0) {
    cam.back += cam.vel.back; cam.up += cam.vel.up; cam.ahead += cam.vel.ahead; cam.lookUp += cam.vel.lookUp;
    if (--cam.trans === 0) { const t = cam.target; cam.back = t.back; cam.up = t.up; cam.ahead = t.ahead; cam.lookUp = t.lookUp; }
    return;
  }
  const idx = S.cam.length ? KSim.cameraNext(S, cam.idx) : -1; if (idx < 0 || idx === cam.idx) return;
  const t = KSim.cameraParams(S, idx), N = CAM_FRAMES;
  cam.idx = idx; cam.target = t; cam.far = t.far; cam.trans = N;
  cam.vel = { back: (t.back - cam.back) / N, up: (t.up - cam.up) / N, ahead: (t.ahead - cam.ahead) / N, lookUp: (t.lookUp - cam.lookUp) / N };
  echoStart(); KSnd.se('KD_SE_game_14');   // sound id 0x14 (game_14) plays when the camera starts pulling back (FUN_00029948, A102)
}
// Zoom echo when the camera steps out (FUN_00034e58, 34e90, 34f94, called from FUN_00029948 with 0, 3.0 and 30 frames, A108): the frame as it was is kept, and for 30 frames four copies are drawn over the scene.
// x runs 1 to 3 and y 1 to 0 in equal steps; copy i (4 down to 1) is scaled max(x - i/10, 1) about the centre at alpha 0.25 * y
const echo = { on: false, want: false, x: 1, y: 1, dx: 0, dy: 0, n: 0, img: null };
function echoStart() { if (OFF('echo')) return; echo.want = true; echo.on = false; echo.x = 1; echo.y = 1; echo.dx = (3 - 1) / 30; echo.dy = (0 - 1) / 30; echo.n = 30; }
function echoCapture() { if (!echo.want) return; echo.want = false; if (!echo.img) echo.img = document.createElement('canvas'); echo.img.width = canvas.width; echo.img.height = canvas.height; try { echo.img.getContext('2d').drawImage(canvas, 0, 0); echo.on = true; } catch (e) {} }
function echoDraw(W, H) {
  if (!echo.on || !echo.img) return;
  hx.save(); for (let i = 4; i >= 1; i--) { const sc = Math.max(echo.x - i / 10, 1); hx.globalAlpha = Math.max(0, 0.25 * echo.y); hx.drawImage(echo.img, W / 2 - W * sc / 2, H / 2 - H * sc / 2, W * sc, H * sc); } hx.restore();
}
function draw(alpha) {
  const dpr = Math.min(window.devicePixelRatio || 1, 2);
  const w = Math.floor(canvas.clientWidth * dpr), h = Math.floor(canvas.clientHeight * dpr);
  if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; }
  { const c = play.mis.clear || [0.55, 0.75, 0.95]; gl.viewport(0, 0, w, h); gl.clearColor(c[0], c[1], c[2], 1); }   // the stage's own clear colour from GRAPHICS (A116); S015 and S017 have no GRAPHICS section and keep the old blue
  gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT); gl.enable(gl.DEPTH_TEST); setCull();
  if (!G.ready || !S) return;
  drawIcon(performance.now());
  G.tris = 0;
  const R = KSim.radius(S);
  const pos = [0,1,2].map(k => prevPos[k] + (S.pos[k] - prevPos[k]) * alpha);
  // camera from the stage's CAMERA_DATA table. The engine puts the eye at ball + (prince to ball direction) * row offset with no easing (FUN_00028cb8), the prince
  // sitting exactly behind the ball along his own yaw (FUN_000271a4), so the heading is the interpolated yaw. Rows change by camStep (A102)
  if (!cam.ready) camInit();
  cam.yaw = prevYaw + (S.yaw - prevYaw) * alpha;
  const cfx = Math.sin(cam.yaw), cfz = Math.cos(cam.yaw), pv = cam.pv || cam, mix = k => (pv[k] || 0) + ((cam[k] || 0) - (pv[k] || 0)) * alpha, cHop = mix('hop'), cBack = mix('back'), cUp = mix('up'), cAhead = mix('ahead'), cLook = mix('lookUp');
  const GALCAM = MODE === 'extra' && EXG === 3 && GAL && !OPT.galcam_off;   // Galaga: FUN_0002918c overwrites eye and target with fixed world points after the table camera (A164)
  const eyeFull = GALCAM ? (GALOLD ? GALCAM_EYE : GALCAM_EYE2).slice() : [pos[0] - cfx * cBack, pos[1] + cUp, pos[2] - cfz * cBack];
  // keep the camera inside the room, as the engine does (FUN_000295ec, A112). One ray from the ball to the wanted eye against the stage's camera hit data. No hit: nothing changes. A hit at fraction f of the way
  // swings the eye straight up, about the horizontal axis across the view, by 10 degrees + 75 degrees * (1 - f), but never past 85 degrees of elevation, at the same distance and with no easing; the eye is then kept
  // at least 0.1 cm above the floor. (My old rule shrank the distance and eased back; the engine does neither.) cam.L is the eye distance, used below to hide the prince when the camera is on top of the ball
  const hopA = cAhead * (1 - Math.min(1, cHop));   // over the ball the look-at point comes back to it, so the ball stays in the picture (A220)
  const tgt = GALCAM ? [0, 0, 0] : [pos[0] + cfx * hopA, pos[1] + cLook, pos[2] + cfz * hopA];
  const rb = [eyeFull[0] - pos[0], eyeFull[1] - pos[1], eyeFull[2] - pos[2]], lb = Math.hypot(rb[0], rb[1], rb[2]) || 1;   // the test ray: ball to the wanted eye
  const d0 = [eyeFull[0] - tgt[0], eyeFull[1] - tgt[1], eyeFull[2] - tgt[2]], len0 = Math.hypot(d0[0], d0[1], d0[2]) || 1, hz = Math.hypot(d0[0], d0[2]) || 1, e0 = Math.atan2(d0[1], hz);   // the swing turns the eye round the look-at point (c60c: eye = look + R * (eye - look))
  let e = e0; { const t = GALCAM || (EXG === 2 && S.hitWater) || (MODE === 'extra' && EXG === 1 && !OPT.pacray) ? null : KSim.rayHit(S, pos[0], pos[1], pos[2], rb[0] / lb, rb[1] / lb, rb[2] / lb, lb, CAMSIDE !== '2');
    if (t !== null) { const f = t / lb, sw = Math.min(10 + 75 * Math.min(1, Math.max(0, 1 - f)), 85 - e0 * 180 / Math.PI); e = e0 + Math.max(0, sw) * Math.PI / 180; } }
  if (cHop > 0.001 && !GALCAM) e = Math.max(e, e + (82 * Math.PI / 180 - e) * cHop);   // the U-turn: up over the ball while the prince hops, then back down (A220)
  cam.e = e; cam.L = lb;
  const eye = GALCAM ? eyeFull : [tgt[0] + d0[0] / hz * Math.cos(e) * len0, Math.max(pos[1] - R + 0.1, tgt[1] + Math.sin(e) * len0), tgt[2] + d0[2] / hz * Math.cos(e) * len0];
  cam.eyeY = eye[1];
  const far = OPT.far ? Math.max(play.mis.far || 800, stageFar()) : FARMODE === 'old' ? Math.max(cam.far, play.mis.far || 800, play.mis.far2 || 0, cam.back * 3) : (play.mis.far || 800);   // The scene camera (the singleton FUN_0002bca8 draws the world with) gets the FIRST near/far pair of GRAPHICS (A52); the second pair goes to another object. Far is fixed per stage, 800 cm in stage 1. ?far=old brings back the longer clip range I used before
  // The original's scene camera is perspective(fov 48 degrees HORIZONTAL, aspect = height / width): FUN_0002a8b8, fov 0x42400000 set in FUN_0002c5xx. Vertical is 33 degrees at 3:2 (A88)
  const pj = M.persp(Math.max(2 * Math.atan(Math.tan(24 * Math.PI / 180) * h / w), VIEWWIDE ? 2 * Math.atan(Math.tan(24 * Math.PI / 180) / 1.5) : 0), w / h, Math.max(R * 0.03, 0.05), far);
  galMirror = GALCAM && !GALOLD; if (galMirror) pj[0] = -pj[0];
  if (GALCAM && GALOLD && !OPT.galshift_off) pj[9] = -0.19;   // Galaga: the picture sits 9.5 percent of the screen height higher (original video 136040 points: ball at 68 percent of the height, first ship row at 18; the port had 82 and 27; A182)
  const vp = M.mul(pj, M.look(eye, tgt, GALCAM && GALOLD && GALROLL() ? [0,-1,0] : [0,1,0]));
  gl.useProgram(P); gl.uniform1f(L.alpha, 1); gl.uniform1f(L.flat, 0); gl.uniform3f(L.light, LIGHTS[SET.light][1], LIGHTS[SET.light][2], LIGHTS[SET.light][3]); gl.uniformMatrix4fv(L.vp, false, vp); gl.uniform1i(L.tex, 0);
  gl.enableVertexAttribArray(L.pos); gl.enableVertexAttribArray(L.nrm); gl.enableVertexAttribArray(L.uv);
  { // see-through cutout (option, off by default): map and loose objects that are nearer the camera than the ball centre fade out in a disc round the ball on screen. The original has no such thing (A167)
    const fy = Math.max(2 * Math.atan(Math.tan(24 * Math.PI / 180) * h / w), VIEWWIDE ? 2 * Math.atan(Math.tan(24 * Math.PI / 180) / 1.5) : 0), cw = vp[3] * pos[0] + vp[7] * pos[1] + vp[11] * pos[2] + vp[15];
    if ((OPT.cutout || OPT.cutbig) && !GALCAM && cw > 0.05) gl.uniform4f(L.cut, (vp[0] * pos[0] + vp[4] * pos[1] + vp[8] * pos[2] + vp[12]) / cw, (vp[1] * pos[0] + vp[5] * pos[1] + vp[9] * pos[2] + vp[13]) / cw, Math.min(OPT.cutbig ? 0.85 : 0.6, (OPT.cutbig ? 2.6 : 1.6) * R / (cw * Math.tan(fy / 2))), cw - R * 0.9); else gl.uniform4f(L.cut, 0, 0, 0, 0);
    gl.uniform1f(L.asp, w / h);
  }
  // map
  bindGroup(mg); for (const m of mg.man.models) drawModel(mg, m, M.I());
  // loose objects
  bindGroup(og);
  for (const o of S.objs) { if ((o.state !== 'map' && o.state !== 'fly') || o.stopped) continue; const an = S.info[o.n].anim; let m = og.mods[an ? an.frames[Math.floor((o.aph || 0) + alpha * an.speed) % an.frames.length] : o.model] || og.mods[o.model]; if (!m) continue;   // flip-book monos (A59)
    let sc = o.sc !== undefined ? o.sc : 1; if (o.born !== undefined) { const d = Math.hypot(o.pos[0] - pos[0], o.pos[2] - pos[2]); const k = (S.frame + alpha - o.born - Math.min(d / 40, 24)) / 10; if (k <= 0) continue; if (k < 1) { const c = 1.70158, x = k - 1; sc = 1 + (c + 1) * x * x * x + c * x * x; } }   // grow in over ~0.35 s, nearer ones first
    drawModel(og, m, M.fromR3(o.state === 'fly' && o.spin && o.ppos ? turned(o.rot, o.spin.ax, -(1 - alpha) * o.spin.w) : o.rot, o.ppos ? [0,1,2].map(q => o.ppos[q] + (o.pos[q] - o.ppos[q]) * alpha) : o.pos, sc)); }
  // water ripples (A139): the engine draws the GiFx02 quad (100 cm, flat) at the water point with depth test GL_ALWAYS (FUN_00034d58). Lighting state, blend mode and draw order are my guesses: unlit, normal alpha blend, before the ball
  if (S.ripples && S.ripples.length) {
    if (!ripQ) ripQ = makeRippleQuad();
    if (ripQ.tex) {
      gl.bindBuffer(gl.ARRAY_BUFFER, ripQ.vbo); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, ripQ.ibo);
      gl.vertexAttribPointer(L.pos, 3, gl.FLOAT, false, 32, 0); gl.vertexAttribPointer(L.nrm, 3, gl.FLOAT, false, 32, 12); gl.vertexAttribPointer(L.uv, 2, gl.FLOAT, false, 32, 24);
      gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, ripQ.tex); gl.uniform1f(L.use, 1); gl.uniform1f(L.flat, 1);
      gl.disable(gl.CULL_FACE); gl.depthFunc(gl.ALWAYS); gl.depthMask(false);
      for (const r of S.ripples) { gl.uniform1f(L.alpha, r.alpha); gl.uniformMatrix4fv(L.model, false, M.fromR3([1,0,0, 0,1,0, 0,0,1], r.pos, r.scale)); gl.drawElements(gl.TRIANGLES, 6, gl.UNSIGNED_SHORT, 0); }
      gl.depthMask(true); gl.depthFunc(gl.LESS); gl.uniform1f(L.alpha, 1); gl.uniform1f(L.flat, 0); setCull(); bindGroup(og);   // the ripple quad bound its own buffers; the attached objects drawn next need the object buffers back (they vanished in water, tester 2026-11-27)
    }
  }
  gl.uniform4f(L.cut, 0, 0, 0, 0);   // the ball, its attached objects and the prince are never cut
  const bpos = pos; ballR = spinAt(alpha); pulse *= Math.pow(0.86, Math.min(0.1, last_dt || 0.017) * 60);   // the same fade on every screen
  G.vp = vp.slice ? vp.slice() : vp;
  { const cw = vp[3] * bpos[0] + vp[7] * bpos[1] + vp[11] * bpos[2] + vp[15]; if (cw > 0.01) G.ballScr = { x: (vp[0] * bpos[0] + vp[4] * bpos[1] + vp[8] * bpos[2] + vp[12]) / cw * 0.5 + 0.5, y: 0.5 - (vp[1] * bpos[0] + vp[5] * bpos[1] + vp[9] * bpos[2] + vp[13]) / cw * 0.5, r: R / cw * 0.5 * h / Math.tan(0.45) / h }; }   // screen position and radius (as a fraction of screen height) for the 2D effects
  // attached objects: world = T(ball) * R * [lrot | lpos]
  const blink = (kin && kin.gone) || (MODE === 'extra' && EXG === 1 && PAC && PAC.blinkOff);   // Pac-Man stunned: ball, prince and models flash, 10 frames on and 10 off (FUN_00050a4c)
  for (const o of (blink || (MODE === 'extra' && EXG === 1) ? [] : S.attached)) {   // Pac-Man eats what it picks up: nothing is drawn on its model (tester, P11)
    const an = S.info[o.n].anim, m = og.mods[an ? an.frames[Math.floor((o.aph || 0) + alpha * an.speed * 3) % an.frames.length] : o.model] || og.mods[o.model]; if (!m) continue;   // stuck monos animate at three times the speed (A59)
    const wr = KSim.mmul(ballR, o.lrot), wp = KSim.mvec(ballR, o.lpos);
    drawModel(og, m, objMat(wr, [bpos[0] + wp[0], bpos[1] + wp[1], bpos[2] + wp[2]]));
  }
  // prince, behind the ball (PLACEHOLDER P15: placement, scale, walk cycle order and which way the model faces are guesses)
  if (ou && !blink && S.diam < 100 && (cam.L === undefined || cam.L > R * 3.5)) {   // hidden if the clipped camera is right on top of it
    const yawI = prevYaw + (S.yaw - prevYaw) * alpha + (GAL && GALCAM ? galSwing : 0), m = ou.mods['GiOujiM' + (S.flipT > 0 ? 0 : [0, 1, 0, 2][ouji.pat % 4])], fx = Math.sin(yawI), fz = Math.cos(yawI);
    let off = KSim.tableParams(S).oujiZ; {   // distance behind the ball centre: the speed table's column 17 (f32OujiOffsetZ), not my R + 1.6 (A89)
      const t = KSim.rayHit(S, pos[0], pos[1] - R * 0.5, pos[2], -fx, 0, -fz, off + 1.5); if (t !== null) off = Math.max(R * 0.6, t - 1.5); }   // do not stand inside a wall behind the ball
    const c = Math.cos(yawI), sn = Math.sin(yawI), Ry = [-c,0,-sn, 0,1,0, sn,0,-c];    // rotY(yaw + 180 degrees), like the original's prince matrix (FUN_00025bf4): the model's -z face points along the roll direction (A81)
    const galFlip = GALCAM && GALOLD && GALROLL();   // Galaga: the camera is rolled 180 degrees, so the prince is turned over and stands on the screen-bottom side of the ball, head up on screen (tester: he was upside down, A173)
    const ppos = [pos[0] - fx * off, galFlip ? pos[1] + R : pos[1] - R, pos[2] - fz * off];
    if (S.flipT > 0) {   // quick turn (A66, A89): FUN_00026f24 puts him on a straight line over the ball along the heading the hop started with, from z0 behind to z0 in front, peak 2 x diameter high (sin of progress x pi)
      const t = Math.max(0, Math.min(1, 1 - (S.flipT - alpha) / S.flipN)), f0x = Math.sin(S.flipYaw0), f0z = Math.cos(S.flipYaw0), z0 = KSim.tableParams(S).oujiZ;
      ppos[0] = pos[0] + f0x * z0 * (2 * t - 1); ppos[2] = pos[2] + f0z * z0 * (2 * t - 1); ppos[1] += Math.sin(Math.PI * t) * 2 * S.diam; G.princeScr = true;
    }
    // lean into the roll and bob with each step (A63). The model faces -z, so a lean about its x axis tips the head forward
    const moving = S.speed > 0.05, lean = S.dash || (galFlip && moving) ? 0.28 : moving ? Math.min(0.1, S.speed * 0.03) : 0, ca = Math.cos(lean), sa = Math.sin(lean);
    const gs = galFlip ? -1 : 1, Ml = [1, 0, 0, 0, ca, -sa * gs, 0, sa * gs, ca]; const Rl = galFlip ? KSim.mmul(KSim.mmul(Ry, [-1, 0, 0, 0, -1, 0, 0, 0, 1]), Ml) : KSim.mmul(Ry, Ml);   // Galaga: turn over first, then lean in the prince's own frame so he tips toward the push side ppos[1] += (moving ? Math.abs(Math.sin((ouji.pat + ouji.t / 4) * Math.PI / 2)) * 0.12 : 0) * (galFlip ? -1 : 1);
    bindGroup(ou); if (m) drawModel(ou, m, M.fromR3(Rl, ppos, 1));
  }
  // ball
  if (blink) return;
  if (MODE === 'extra' && EXG === 1 && PAC && og) {   // Pac-Man: the Pac-Man model (the powered one while the ghosts are blue) takes the place of the ball core, turned the way the camera looks (FUN_00050c74: yaw + pi; size is my guess, A160)
    const nm = PAC.fright > 0 ? 'PACMAN3' : 'PACMAN', pi = S.info[nm], pm = pi && og.mods[pi.model];
    if (pm) { const R0 = S.startDiam / 2, Rd = R0 + (R - R0) * 0.38, yw = prevYaw + (S.yaw - prevYaw) * alpha; bindGroup(og); drawModel(og, pm, M.fromR3(eulY(-yw + Math.PI), bpos, Rd / R0 * (1 + 0.05 * pulse))); return; }
  }
  drawCore(bpos);
}
function drawCore(bpos) {
  const R = S.diam / 2;
  gl.bindBuffer(gl.ARRAY_BUFFER, ball.vbo); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, ball.ibo);
  gl.vertexAttribPointer(L.pos, 3, gl.FLOAT, false, 32, 0); gl.vertexAttribPointer(L.nrm, 3, gl.FLOAT, false, 32, 12); gl.vertexAttribPointer(L.uv, 2, gl.FLOAT, false, 32, 24);
  { const R0 = S.startDiam / 2, Rd = EXG === 2 && MODE === 'extra' ? (S.diam + S.attached.length * 0.1) / 2 : R0 + (R - R0) * 0.38;   // Kuma (FUN_0002bca8, mini game 2): the core is drawn at the full size, scale = (d - 10) / 100 + 0.1 + objects / 1000 of a 100 cm model, so it swallows what sticks to it (A216). Elsewhere the core is drawn smaller than the physical ball: diameter = start + (d - start) * DispScaleRatio 0.38 (KatamariMain.cppi gYm_KatamariMakeScaleMatrix, drawn with mScaleDisp, A111)
    gl.uniformMatrix4fv(L.model, false, M.fromR3(ballR, bpos, Rd * (1 + 0.05 * pulse))); } gl.uniform1f(L.use, 1); gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, ball.tex);
  if (OPT.ballflat) gl.uniform1f(L.flat, 1);   // E7 option: the ball is drawn without lighting, the objects keep the chosen lighting
  gl.drawElements(gl.TRIANGLES, ball.n, gl.UNSIGNED_SHORT, 0);
  gl.uniform1f(L.flat, 0);
}

// ---- HUD: original art (GAMEDATA / IMAGE .dat), layout is mine (PLACEHOLDER P16) ----
const hudc = $('hud'), hx = hudc.getContext('2d');
const IMGS = { CRASH: 'art/nonny/CRASH.png', EXTEK: 'ui/GAMEDT2x/GiEXTEKE.png', EXTEKJ: 'ui/GAMEDT2x/GiEXTEKJ.png', EXGAL1: 'ui/GAMEDT2x/GiEXGAL1.png', KFACE: 'ui/IMAGE/SYSIMG04.png', KFLOW: 'ui/IMAGE/SYSIMG03.png', SIZEB: 'ui/GAMEDT2x/GiSIZEB.png', SIZEF: 'ui/GAMEDT2x/GiSIZEF.png', NUMW: 'ui/GAMEDT2x/GiNUM_W.png', NUMO: 'ui/GAMEDT2x/GiNUM_O.png', TIMER: 'ui/GAMEDT2x/GiTIMER.png', PAD: 'ui/IMAGE/SYSPAD.png', PADC: 'ui/IMAGE/SYSPADC.png', FX1: 'ui/GAMEDT2x/GiFx01.png', FX3: 'ui/GAMEDT2x/GiFx03.png', MONO: 'ui/GAMEDT2x/GiMONO.png', TIMERH: 'ui/GAMEDT2x/GiTIMERH.png', EARTH: 'ui/GAMEDT2x/GiEARTH.png', OUJI: 'ui/GAMEDT2x/GiOUJI.png', HAND: 'ui/GAMEDT2x/GiHAND.png', FX2: 'ui/GAMEDT2x/GiFx02.png', OUJI2: 'ui/GAMEDT2x/GiOUJI2.png', OUJINS: 'ui/GAMEDT2x/GiOUJI_NS.png', OUJIPUFF: 'ui/GAMEDT2x/OUJI_TIRED_PUFF.png' };
async function loadUI(task) { await Promise.all(Object.entries(IMGS).map(async ([k, u]) => { try { UI[k] = await loadImage(u); } catch (e) { G.err.push(String(e)); } task && task.step(1); })); }
// glyph cells of the number sheets. big: 44x56, digits 0-4 on row 0, 5-9 on row 1. small: 32x40 on rows 2-3, row 3 also has c (cell 5) and m (cell 6)
function glyph(ch) {
  if (ch >= '0' && ch <= '9') { const d = +ch; return { x: (d % 5) * 44, y: d < 5 ? 0 : 56, w: 44, h: 56 }; }
  if (ch === 'c') return { x: 160, y: 152, w: 32, h: 40 }; if (ch === 'm') return { x: 192, y: 152, w: 32, h: 40 }; return null;
}
// The size numbers with the original's spacing, in units of the sheet (a digit is 49 high). Digits advance by their cell; the letters sit close together, measured on the South American Ruins and Big City videos (A251)
const NUMX = [[4, 39], [20, 39], [4, 39], [4, 39], [4, 39], [3, 39], [4, 39], [4, 39], [4, 39], [4, 39]];
function drawNum(str, x, y, hgt, sheet) {   // returns the width
  const img = UI[sheet]; if (!img) return 0; const k = hgt / 49; let pen = 0, last = '';
  for (const ch of str) {
    if (ch === 'c' || ch === 'm') { const w = ch === 'c' ? 12 : 20; pen += last === 'c' ? 5.5 : last === 'm' ? 4.5 : ch === 'c' ? 4 : 1.5; hx.drawImage(img, ch === 'c' ? 168 : 196, 172, w, 16, x + pen * k, y + 33 * k, w * k, 16 * k); pen += w; }
    else if (ch >= '0' && ch <= '9') { const d = +ch, [a, b] = NUMX[d]; if (last === 'c' || last === 'm') pen += 1; hx.drawImage(img, (d % 5) * 44 + a, d < 5 ? 4 : 60, b - a + 1, 49, x + (pen + a) * k, y, (b - a + 1) * k, hgt); pen += 44; }
    last = ch;
  }
  return pen * k;
}
function fmtDiamHud(cm) {   // as the original shows it: 6cm4mm, 1m24cm1mm
  const t = Math.floor(Math.fround(Math.fround(cm) * 10) + 1e-6), m = Math.floor(t / 1000), c = Math.floor((t % 1000) / 10), mm = t % 10;
  return m > 0 ? m + 'm' + String(c).padStart(2, '0') + 'cm' + mm + 'mm' : c > 0 ? c + 'cm' + mm + 'mm' : mm + 'mm';   // tester: 4.028632 m is 4m02cm8mm (A72)
}
function fmtDiam(cm) { return fmtDiamHud(cm); }
// GiEXGAL1 holds the art STAGE 1, STAGE 2 and STAGE 3 (rows 37, 109 and 178 of the 512 x 256 sheet); the binary's draw call for it was not found, so the place, size and time (2.5 s, fading) are mine (A166)
// Tekken trick popup (A168): GiEXTEKE / GiEXTEKJ hold the seven trick names, six trick icons and COMBO2 / COMBO3 (FUN_0003279c picks them by trick index; the name rows are in category order, row 6 is NO SKILL).
// The binary scales a popup object in 15 frame pulses (FUN_00032880); where it draws and how it stacks is not in the code I could follow, so the port pops one line per pulse, centred, newest on the bottom
const TEK_NAME = { e: [[122,14,416,52],[51,77,481,120],[99,141,436,182],[29,205,484,245],[36,265,479,306],[66,332,463,375],[23,386,246,441]], j: [[34,9,477,54],[126,69,402,125],[65,133,437,185],[104,198,384,250],[34,261,485,310],[120,325,392,380],[15,386,245,446]] };
const TEK_ICON = [[265,386,291,424],[301,390,340,420],[344,386,381,422],[385,388,425,421],[428,398,469,414],[471,392,511,421]], TEK_COMBO = [null, null, [11,459,247,505], [262,459,493,505]];
function tekPopup(W, H) {
  const q = MODE === 'extra' && EXG === 2 && EX && EX.seq; if (!q || q.st !== 3) return;
  const ja = window.KText && KText.lang === 'ja', img = ja ? UI.EXTEKJ : UI.EXTEK, tab = ja ? TEK_NAME.j : TEK_NAME.e; if (!img) return;
  const t = EX.techs, b = EX.bonus || 0, items = t.length ? t.map(k => ({ r: tab[k], ic: TEK_ICON[k] })) : [{ r: tab[6] }];
  if (b >= 2) items.push({ r: TEK_COMBO[OPT.combo3 && t.length === 3 ? 3 : b] });   // combo3: any three tricks show the x3 picture, the score stays the binary's
  const shown = Math.min(q.i + 1, items.length), lh = Math.min(H * 0.13, 60), sc = lh / 52, cy0 = H * 0.5 - (items.length - 1) * lh * 0.5, prog = 1 - Math.max(q.p, 0) / 15;
  items.slice(0, shown).forEach((it, k) => {
    const [x0, y0, x1, y1] = it.r, w = (x1 - x0) * sc, h = (y1 - y0) * sc, pop = k === shown - 1 && q.i < items.length ? 1 + 0.5 * (1 - prog) : 1, ic = it.ic, iw = ic ? (ic[2] - ic[0]) * sc : 0, tot = w + (ic ? iw + 10 : 0);
    hx.save(); hx.translate(W / 2, cy0 + k * lh); hx.scale(pop, pop); hx.globalAlpha = k === shown - 1 && q.i < items.length ? Math.min(1, 0.4 + prog) : 1;
    let x = -tot / 2; if (ic) { hx.drawImage(img, ic[0], ic[1], ic[2] - ic[0], ic[3] - ic[1], x, -(ic[3] - ic[1]) * sc / 2, iw, (ic[3] - ic[1]) * sc); x += iw + 10; }
    hx.drawImage(img, x0, y0, x1 - x0, y1 - y0, x, -h / 2, w, h); hx.restore();
  });
}
// Tekken item counter (A169, tester screenshot of the original): the six trick items as icons with two digit counts, three rows in two columns under the size, a count turns red (the orange digit sheet) when it
// reaches the number the trick needs (8 mushrooms, 8 grapes, 8 beehives, 10 rabbits, 10 fish, 10 boars). Order and icons are the sheet's; the exact position is a guess from the screenshot
function tekHud(W, H, gs) {
  if (!(MODE === 'extra' && EXG === 2) || !UI.EXTEK) return;
  const cnt = EX.tek ? EX.tek.slice() : [0, 0, 0, 0, 0, 0];
  const rh = Math.max(16, gs * 0.17), x0 = 10, y0 = gs * 0.64 + gs * 0.26 + 26, colW = rh * 3.3;
  for (let k = 0; k < 6; k++) {
    const col = k < 3 ? 0 : 1, row = k % 3, x = x0 + col * colW, y = y0 + row * rh * 1.05, ic = TEK_ICON[k], iw = ic[2] - ic[0], ih = ic[3] - ic[1], sc = rh * 0.9 / 40;
    hx.drawImage(UI.EXTEK, ic[0], ic[1], iw, ih, x + (rh * 0.9 - iw * sc) / 2, y + (rh * 0.9 - ih * sc) / 2, iw * sc, ih * sc);
    hx.save(); hx.shadowColor = '#000a'; hx.shadowBlur = 3; drawNum(String(Math.min(99, cnt[k])).padStart(2, '0'), x + rh * 1.1, y, rh * 0.9, cnt[k] >= TEK_MIN[k] ? 'NUMO' : 'NUMW'); hx.restore();
  }
}
// Pac-Man maze map (tester: the original shows the maze map, P11). The art for it was not found, so this draws the walkways from the maze table (north up, the ball facing +z at yaw 0), with the dots, the ghosts and Pac-Man. Position and look are guesses
function pacMap(W, H, gs) {
  if (!(MODE === 'extra' && EXG === 1) || !MAZE || !PAC) return;
  const N = MAZE.nodes, sz = Math.min(150, W * 0.3), pad = 6, sx = (sz - 2 * pad) / 300, x0 = 10, y0 = gs * 0.64 + gs * 0.26 + 52, X = x => x0 + pad + (x + 150) * sx, Z = z => y0 + pad + (150 - z) * sx;
  hx.save(); hx.globalAlpha = 0.8; hx.fillStyle = '#000b'; hx.fillRect(x0, y0, sz, sz); hx.strokeStyle = '#3aa0ff'; hx.lineWidth = 2; hx.beginPath();
  for (const e of MAZE.edges) { hx.moveTo(X(N[e[0]][0]), Z(-N[e[0]][1])); hx.lineTo(X(N[e[1]][0]), Z(-N[e[1]][1])); }
  hx.stroke(); hx.fillStyle = '#ffd890';
  for (const o of S.objs) if ((o.n === 'COCKIE' || o.n === 'PCOCKIE') && o.state === 'map' && !o.dropped)   /* thrown-off dots are not drawn on the small map (testers 2026-12-10, A180) */ hx.fillRect(X(o.pos[0]) - 1, Z(o.pos[2]) - 1, o.n === 'PCOCKIE' ? 4 : 2, o.n === 'PCOCKIE' ? 4 : 2);
  const cols = ['#ff3030', '#40b0ff', '#ff9a30', '#ff80c0']; PAC.ghosts.forEach((g, i) => { const q = KPac.pose(PAC, g); hx.fillStyle = g.st === 1 ? '#5060ff' : g.st === 2 ? '#fff' : cols[i]; hx.beginPath(); hx.arc(X(q.x), Z(-q.z), 3.5, 0, 7); hx.fill(); });
  hx.fillStyle = '#ffe800'; hx.beginPath(); hx.arc(X(S.pos[0]), Z(S.pos[2]), 4.5, 0, 7); hx.fill(); hx.restore();
}
function galBanner(W, H) {
  const b = typeof EX !== 'undefined' && EX && EX.banner; if (!(MODE === 'extra' && EXG === 3 && b && UI.EXGAL1)) return;
  const age = (S.frame - b.f) / KSim.FPS, T = 2.5; if (age < 0 || age > T) return;
  const rows = [[37, 31], [109, 31], [178, 31]][b.n - 1], sw = 270, sh = rows[1] + 6, dw = Math.min(W * 0.5, 300), dh = dw * sh / sw;
  hx.save(); hx.globalAlpha = age < 0.3 ? age / 0.3 : age > T - 0.5 ? (T - age) / 0.5 : 1; hx.drawImage(UI.EXGAL1, 118, rows[0] - 3, sw, sh, (W - dw) / 2, H * 0.38, dw, dh); hx.restore();
}
// One HUD scale for everything drawn on the HUD canvas and for the page buttons (--us, --gs): 1 up to a 700 px short side (phones and iPads keep the sizes they had), then it grows with the window, so a desktop window gets a bigger clock, rolled-up window and size gauge (A202)
const uiScale = (w, h) => Math.max(1, Math.min(2.4, Math.min(w, h) / 700));
function syncUiScale() { if (!document.documentElement || !document.documentElement.style || !window.innerWidth) return; const w = window.innerWidth, h = window.innerHeight, us = uiScale(w, h), r = document.documentElement.style; r.setProperty('--us', us.toFixed(3)); r.setProperty('--gs', Math.round(us * Math.max(120, Math.min(190, Math.min(w, h) / us * 0.3))) + 'px'); }
if (window.addEventListener) window.addEventListener('resize', syncUiScale); syncUiScale();
function drawHud() {
  const dpr = Math.min(window.devicePixelRatio || 1, 2); drawHud0(dpr); hx.setTransform(dpr, 0, 0, dpr, 0, 0);   // the popups after this draw in plain pixels
}
function drawHud0(dpr) {
  const cw = hudc.clientWidth, ch = hudc.clientHeight, US = uiScale(cw, ch), W = cw / US, H = ch / US;
  if (hudc.width !== Math.floor(cw * dpr) || hudc.height !== Math.floor(ch * dpr)) { hudc.width = Math.floor(cw * dpr); hudc.height = Math.floor(ch * dpr); }
  hx.setTransform(dpr, 0, 0, dpr, 0, 0); hx.clearRect(0, 0, cw, ch); hx.setTransform(dpr * US, 0, 0, dpr * US, 0, 0);
  if (!G.ready || !S) return;
  echoDraw(W, H);
  galBanner(W, H); tekPopup(W, H);
  const gs = Math.max(120, Math.min(190, Math.min(W, H) * 0.3));
  // size gauge (A140, FUN_00031568): the green back gear (GiSIZEB) and the rainbow front gear (GiSIZEF) are both scaled from the screen corner by s = 0.3 + 0.7 * min(1.5, (diameter - start) / (goal - start)), and pulse against each other:
  // back * (1 + 0.05 sin a), front * (1 - 0.05 sin a), where a steps by 45 degrees every 3 frames (24 frame cycle). Which of the two takes the plus sign is my guess (the back one is drawn first); gs is my full size
  const prog = MODE === 'exact' ? 0 : Math.min(1.5, (S.diam - S.startDiam) / Math.max(S.goal - S.startDiam, 1e-6)), gsc = 0.3 + 0.7 * prog, pul = 0.05 * Math.sin(Math.PI / 4 * (Math.floor(S.frame / 3) + 1));
  hx.save(); hx.globalAlpha = 0.78;   // testers 2026-12-18: the gauge is a little see-through and sits behind the other HUD text (the Kuma counters and the Pac-Man map were drawn under it)
  if (UI.SIZEB && MODE !== 'exact') { const w = gs * gsc * (1 + pul); hx.drawImage(UI.SIZEB, 0, 0, w, w); }
  if (UI.SIZEF && MODE !== 'exact') { const w = gs * gsc * (1 - pul); hx.drawImage(UI.SIZEF, 0, 0, w, w); }
  hx.restore(); tekHud(W, H, gs); pacMap(W, H, gs);
  // size number
  const nh = gs * 0.26; if (MODE !== 'exact') { hx.save(); hx.shadowColor = '#000a'; hx.shadowBlur = 4; drawNum(MODE === 'extra' && EXG === 1 && OPT.pachud ? String(pacRemain()) : fmtDiamHud(S.diam), 10, gs * 0.64, nh, 'NUMW'); hx.restore(); }   // Exact Size: the size is the puzzle, so it is not shown (tester)
  // goal marker text
  const gf = Math.round(gs * 0.078); hx.fillStyle = '#fff'; hx.font = `${gf}px KRound, "Arial Rounded MT Bold", system-ui, sans-serif`; hx.shadowColor = '#000'; hx.shadowBlur = 3; hx.fillText(MODE === 'extra' ? exHud() : !OPT.modetext ? '' : MODE === 'exact' || MODE === 'story' ? tr('Goal') + ': ' + (MODE === 'story' && S.targetLabel ? S.targetLabel : fmtDiam(S.goal)) : modeTxt(), 12, gs * 0.64 + (MODE === 'exact' ? gf : nh + gf * 1.25)); if (MODE !== 'extra' && OPT.modetext) hx.fillText(tr('Objects') + ': ' + S.picked, 12, gs * 0.64 + (MODE === 'exact' ? gf : nh + gf * 1.25) + gf * 1.3); hx.shadowBlur = 0;   // the counter is back, under the goal (Nonny 2026-12-23, A254)
  // timer, as in the original (A199: the white digit is the minutes left rounded up, 03 for the first minute of a 3 minute stage, read from the Pac-Man and John's Room Time Attack videos): minutes left in white beside a clock whose needle sweeps once a minute. The last minute turns red and counts seconds (A70)
  const inf = !isFinite(S.timeLimit), el = tFrame() / KSim.FPS, left = inf ? el : Math.max(0, S.timeLimit - el), ts = Math.max(64, Math.min(96, Math.min(W, H) * 0.16)), tx = W - ts - 12, ty = 12;
  const lastMin = !inf && left <= 60, face = lastMin ? UI.TIMERH : UI.TIMER;
  const showTimer = MODE !== 'exact' && MODE !== 'eternal' && !(MODE === 'extra' && EXG === 3);   // no clock in Exact Size and Eternal (tester)
  if (face && showTimer) hx.drawImage(face, tx, ty, ts, ts);
  if (showTimer && UI.HAND) { const a = clockTurn(el, left, S.timeLimit, OPT.bkclock) * Math.PI * 2, k = ts / 128; hx.save(); hx.translate(tx + ts / 2, ty + ts / 2); hx.rotate(a); hx.drawImage(UI.HAND, 0, 0, 24, 76, -12 * k, -63 * k, 24 * k, 76 * k); hx.restore(); }   // GiHAND is the clock's needle, at the size of the face, turned about its round end (Nonny 2026-12-22, checked against the Big City and City Square videos, A242). It used to be drawn by hand here
  if (showTimer) { const n = clockDigit(left, OPT.bkclock), str = String(Math.min(99, n)).padStart(2, '0'), sh = lastMin ? 'NUMO' : 'NUMW', nh2 = ts * 0.46;
    hx.save(); hx.globalAlpha = 0; const w = drawNum(str, 0, 0, nh2, sh); hx.restore();
    hx.save(); hx.shadowColor = '#0008'; hx.shadowBlur = 3; drawNum(str, tx - w - 8, ty + ts * 0.08, nh2, sh); hx.restore(); }
  // dash meter (placeholder look)
  if (S.dashCool > 0 || S.dashT > 0) { const f = S.dashCool > 0 ? 1 - S.dashCool / 240 : 1 - S.dashT / 240; hx.fillStyle = '#0006'; hx.fillRect(tx, ty + ts + 4, ts, 5); hx.fillStyle = S.dashCool > 0 ? '#888' : '#ffd24a'; hx.fillRect(tx, ty + ts + 4, ts * f, 5); }
  // last thing picked up: round tag with the object drawn in it and its name under it (the icon is the real model, drawn in draw() into iconCv)
  if (lastPick && UI.MONO) {
    const ms = ts * 1.1, L = !!OPT.pickleft, mx = L ? 14 : W - ms - 14, my = L ? H - ms - ms * 0.3 - 14 : ty + ts + 16, r = ms * 0.36;
    hx.drawImage(UI.MONO, mx, my, ms, ms);
    hx.save(); hx.beginPath(); hx.arc(mx + ms / 2, my + ms / 2, r, 0, Math.PI * 2); hx.clip(); hx.drawImage(iconCv, mx + ms / 2 - r, my + ms / 2 - r, r * 2, r * 2); hx.restore();
    hx.save(); hx.font = `bold ${Math.round(ms * 0.19)}px system-ui, sans-serif`; hx.textAlign = L ? 'left' : 'right'; hx.fillStyle = '#fff'; hx.shadowColor = '#000'; hx.shadowBlur = 4; hx.fillText(lastPick.label, L ? 8 : W - 8, my + ms + ms * 0.2); hx.restore();
  }
  // prince in the bottom right corner over the earth, like the original (GiOUJI frames: walk cycle, idle, running when dashing or braking)
  if (UI.EARTH && UI.OUJI) {
    const es = Math.max(120, Math.min(260, H * 0.3)); hx.drawImage(UI.EARTH, 32, 26, 126, 132, W - es * 126 / 132, H - es, es * 126 / 132, es);   // the picture's own edges sit on the screen corner
    const fr = [[0, 1, 2, 3], OPT.idle_off ? [0, 0, 0, 0] : [4, 5, 6, 5], [8, 9, 10, 9]][ouji.hs][ouji.hf], ph = es * 0.66;   // walk, idle, dash or brake: ouji.hs and hf are stepped in princeAnim (A253)
    // the whole 60 x 80 cell of the sheet (table 0x8785c: x 1 + 61 col, y 0, 82, 163), so the frames sit on each other like in the original; I had cut each frame on its own and the scuba head moved against him (A257)
    const rw = ph * 96 / 152, uk = rw / 96, ux = W - rw - es * 0.04 - 22 * uk, uy = H - ph - es * 0.02 - 12 * uk, fc = fr & 3, fw = fr >> 2;
    hx.drawImage(S.dashCool > 0 && UI.OUJINS ? UI.OUJINS : UI.OUJI, 2 + 122 * fc, [0, 164, 326][fw], 120, 160, ux, uy, 120 * uk, 160 * uk);
    if (S.dashCool > 0 && UI.OUJIPUFF && !OFF('puff')) {   // A210: while the dash is forbidden the tired prince breathes out Nonny's puff, a cloud with a tired face: it drifts up and left from his head, grows and fades, once every 1.2 s
      // each puff leaves the head in a new random direction, kept on the upper half so it stays on the screen and off his face (Nonny 2026-12-19)
      const k = rw / 96, px = W - rw - es * 0.04, py = H - ph - es * 0.02, pn = Math.floor(performance.now() / 1200), t = (performance.now() % 1200) / 1200, h = Math.sin(pn * 127.1 + 3.7) * 43758.5453, a = Math.PI * (0.3 + 0.75 * (h - Math.floor(h)));
      const pw = 56 * k * (0.55 + 0.3 * t), pH = 75 * k * (0.55 + 0.3 * t), d = rw * (0.5 + 0.22 * t), hcx = px + rw * 0.5 + Math.cos(a) * d, hcy = py + ph * 0.24 - Math.sin(a) * d;
      hx.save(); hx.shadowColor = '#5a3a1099'; hx.shadowBlur = Math.max(2, rw * 0.05); hx.globalAlpha = 0.92 * (t < 0.2 ? t / 0.2 : 1 - (t - 0.2) / 0.8); hx.drawImage(UI.OUJIPUFF, Math.min(W - pw, hcx - pw / 2), hcy - pH / 2, pw, pH); hx.restore();
    }
    if (S.hitWater && UI.OUJI2) hx.drawImage(UI.OUJI2, 2 + 72 * fc, 2 + 72 * fw, 70, 70, ux + 24 * uk, uy + 10 * uk, 70 * uk, 70 * uk);   // in water: the scuba head (GiOUJI2, cells at 1 + 36 col, 1 + 36 row, table 0x878ac), always 12 right and 5 down of the cell (0x33d58)
  }
  // touch stick: drawn where it is held, and parked at the lower left on touch screens while idle
  { const p = pads.S, coarse = window.matchMedia && matchMedia('(pointer: coarse)').matches && !(document.body.classList.contains('noscreen') && !OPT.keeptouch); if (p || coarse) { const ps = 150, bx = p ? p.ox : ps * 0.75 + 14, by = p ? p.oy : ch - ps * 0.75 - 18;
    hx.save(); hx.scale(1 / US, 1 / US); hx.globalAlpha = p ? 0.9 : 0.5; if (UI.PAD) { const rs = ps * 110 / 128; hx.drawImage(UI.PAD, 0, 0, 110, 110, bx - rs / 2, by - rs / 2, rs, rs); }   // the ring fills 110 of the picture's 128 pixels
    let kx = 0, ky = 0; if (p) { kx = p.x - p.ox; ky = p.y - p.oy; const R0 = (qs.get('ctl') === 'stick' || qs.get('ctl') === 'tank') ? PAD_R : padR() * 2, m = Math.hypot(kx, ky); if (m > R0) { kx *= R0 / m; ky *= R0 / m; } kx *= 0.6; ky *= 0.6; }
    if (UI.PADC) hx.drawImage(UI.PADC, bx + kx - 32, by + ky - 32, 64, 64); hx.restore(); } }
}
G.setToast = t => { toast = t; };   // test hook
// The in-game banner (FUN_00034418): 30 frames fade in (1/30 per frame), then the dialog engine types the text at one character per frame (FUN_0003fa9c state 5) and, with the end marker set, finishes on the next frame (state 6 to 7), then 30 frames fade out. No fixed hold: 60 + characters + 2 frames (A172).
const TOASTX = 57;   // frames before the text starts
const bannerToast = text => { const n = TOASTX + Math.ceil(text.length * 2) + 72; return { t: n, t0: n, face: true, text }; };
let warp = null, toast = null, resShown = false, dlgRes = null, failSnd = false, failN = 0;

// Easy: after the score the King adds that it was too easy (Nonny's idea, owner ok 2026-12-22, A235). The wording is mine, in the voice of the game's own strings: We and Us in English, nous and vous in French, wir and du in German, nos and tu in Spanish, the singular the Italian King uses, and the katakana of the Japanese one. Two versions for each, never the same one twice in a row
const EASYTXT = {"en": {"story": [["But wait, Prince.\nWas that not a little easy?", "An extra minute, endless dashing...\nWe could do that in Our sleep.\nWe HAVE done that in Our sleep.", "Try it without all the help.\nWe dare you. Royally."], ["Look at you. Not even out of breath.\nHow suspicious.", "When We were young, everything\nfell off Our katamari. Everything!\nIt built character.", "You might like some character too.\nIt is in the other modes."]], "timeattack": [["Big? Yes, yes, very big.\nBut you had a whole extra minute.", "Do you know what We can do\nin a minute? A moon.\nWe can make a moon.", "Next time, leave Easy\nto the little cousins, Prince."], ["Nothing fell off. Nothing at all!\nIs it glue? Did you use glue?", "It was too easy, that is what it was.\nThe katamari looks bored.", "Give it a challenge, Prince.\nIt is asking nicely."]], "extra": [["What a score! How easy you made it look!\nBecause it was. Easy, We mean.", "Come back in another mode\nand impress Us properly."], ["We are clapping, do you see?\nClap. Clap.\nThat was the Easy clap.", "The big applause is kept\nin another mode, Prince."]]}, "fr": {"story": [["Mais attendez, Prince.\nN'était-ce pas un peu facile ?", "Une minute de plus, un sprint sans fin...\nNous le ferions en dormant.\nNous l'AVONS fait en dormant.", "Essayez donc sans toute cette aide.\nNous vous mettons au défi. Royalement."], ["Regardez-vous. Même pas essoufflé.\nC'est louche.", "Quand nous étions jeune, tout tombait\nde notre katamari. Tout !\nÇa forge le caractère.", "Un peu de caractère vous irait bien.\nIl y en a dans les autres modes."]], "timeattack": [["Gros ? Oui, oui, très gros.\nMais vous aviez une minute de plus.", "Savez-vous ce que nous faisons\nen une minute ? Une lune.\nNous faisons une lune.", "La prochaine fois, laissez le mode\nFacile aux petits cousins, Prince."], ["Rien n'est tombé. Rien du tout !\nC'est de la colle ? Avouez !", "C'était trop facile, voilà tout.\nLe katamari a l'air de s'ennuyer.", "Offrez-lui un défi, Prince.\nIl le demande gentiment."]], "extra": [["Quel score ! Ça avait l'air si facile !\nParce que ça l'était.", "Revenez dans un autre mode\net là, impressionnez-nous."], ["Nous applaudissons, vous voyez ?\nClap. Clap.\nC'était pour le mode Facile.", "Les vrais applaudissements\nsont dans un autre mode, Prince."]]}, "de": {"story": [["Aber warte, Prinz.\nWar das nicht etwas leicht?", "Eine Minute extra, endlos sprinten ...\nDas könnten wir im Schlaf.\nWir HABEN das schon im Schlaf gemacht.", "Versuch es ohne die ganze Hilfe.\nWir fordern dich heraus. Königlich."], ["Sieh dich an. Nicht mal außer Atem.\nSehr verdächtig.", "Als wir jung waren, fiel uns alles\nvom Katamari. Alles!\nDas formt den Charakter.", "Etwas Charakter täte dir auch gut.\nDen gibt es in den anderen Modi."]], "timeattack": [["Groß? Ja, ja, sehr groß.\nAber du hattest eine ganze Minute mehr.", "Weißt du, was wir in einer Minute\nschaffen? Einen Mond.\nWir machen einen Mond.", "Überlass Leicht nächstes Mal\nden kleinen Cousins, Prinz."], ["Nichts ist abgefallen. Gar nichts!\nIst das Kleber? Hast du geklebt?", "Es war zu leicht, das war es.\nDer Katamari wirkt gelangweilt.", "Gib ihm eine Herausforderung, Prinz.\nEr bittet höflich darum."]], "extra": [["Was für Punkte! Das sah so leicht aus!\nWeil es leicht war.", "Komm in einem anderen Modus wieder\nund beeindrucke uns richtig."], ["Wir klatschen, siehst du?\nKlatsch. Klatsch.\nDas war der Leicht-Applaus.", "Den großen Applaus gibt es\nin einem anderen Modus, Prinz."]]}, "it": {"story": [["Aspetta un attimo, Principe.\nNon era un po' facile?", "Un minuto in più, scatti infiniti...\nLo farei anche dormendo.\nL'HO fatto, dormendo.", "Provaci senza tutto questo aiuto.\nTi sfido. Regalmente."], ["Guardati. Nemmeno il fiatone.\nMolto sospetto.", "Quando ero giovane, dalla mia\nkatamari cadeva tutto. Tutto!\nForma il carattere.", "Un po' di carattere serve anche a te.\nSi trova nelle altre modalità."]], "timeattack": [["Grande? Sì, sì, molto grande.\nMa avevi un minuto intero in più.", "Sai cosa faccio io in un minuto?\nUna luna.\nFaccio una luna.", "La prossima volta lascia Facile\nai cuginetti, Principe."], ["Non è caduto niente. Niente!\nÈ colla? Hai usato la colla?", "Era troppo facile, ecco cos'era.\nLa katamari sembra annoiata.", "Dalle una sfida, Principe.\nTe lo chiede per favore."]], "extra": [["Che punteggio! Sembrava così facile!\nPerché lo era.", "Torna in un'altra modalità\ne stupiscimi sul serio."], ["Sto applaudendo, vedi?\nClap. Clap.\nEra l'applauso per Facile.", "Quello grande lo tengo\nper un'altra modalità, Principe."]]}, "es": {"story": [["Pero espera, Príncipe.\n¿No ha sido un poco fácil?", "Un minuto más, correr sin parar...\nEso lo hacemos dormidos.\nLo HEMOS hecho dormidos.", "Prueba sin tanta ayuda.\nTe retamos. Majestuosamente."], ["Mírate. Ni siquiera estás cansado.\nQué sospechoso.", "Cuando éramos jóvenes, se nos caía\ntodo del katamari. ¡Todo!\nEso forja el carácter.", "A ti también te vendría bien.\nEstá en los otros modos."]], "timeattack": [["¿Grande? Sí, sí, muy grande.\nPero tenías un minuto entero de más.", "¿Sabes qué hacemos en un minuto?\nUna luna.\nHacemos una luna.", "La próxima vez, deja el modo Fácil\na los primitos, Príncipe."], ["No se cayó nada. ¡Nada de nada!\n¿Es pegamento? ¿Usaste pegamento?", "Fue demasiado fácil, eso es.\nEl katamari parece aburrido.", "Dale un reto, Príncipe.\nTe lo pide por favor."]], "extra": [["¡Qué puntaje! ¡Parecía tan fácil!\nPorque lo era.", "Vuelve en otro modo\ne impresiónanos de verdad."], ["Estamos aplaudiendo, ¿lo ves?\nPlas. Plas.\nEse era el aplauso del modo Fácil.", "El grande lo guardamos\npara otro modo, Príncipe."]]}, "ja": {"story": [["チョット待ッテ、王子。\n今ノ、カンタンスギナイ？", "1分オマケデ、ダッシュシ放題…\n王様ナラ寝テテモデキマス。\nトイウカ、寝テヤリマシタ。", "次ハオ助ケナシデ、ヤッテミヨ。\n王様カラノ、ロイヤルナ挑戦デス。"], ["アレ、息モ切レテナイネ。\nアヤシイナァ。", "王様ノ若イコロハ、塊カラ\nナンデモポロポロ落チマシタ。\nソレデ強クナッタノデス。", "王子モ、強クナッテミル？\n他ノ難易度デ待ッテマス。"]], "timeattack": [["デカイ？ウン、デカイヨ。\nデモ、1分モオマケシタモンネ。", "1分アッタラ、王様ナニスルト思ウ？\n月デス。\n月、作レチャイマス。", "次ハ「カンタン」ナンテ\nイトコタチニ譲リナサイ、王子。"], ["ナンニモ落チナカッタネ。ナンニモ！\nノリ？ノリデ貼ッタノ？", "カンタンスギタノデス。\n塊モ、タイクツソウデス。", "モット手ゴタエヲアゲテヨ、王子。\n塊カラノオ願イデス。"]], "extra": [["スゴイ点数！カンタンソウダッタネ！\nダッテ、カンタンダモンネ。", "他ノ難易度デ、王様ヲ\nチャントビックリサセテミヨ。"], ["王様、拍手シテマス。見エル？\nパチ。パチ。\n今ノハ「カンタン」用ノ拍手デス。", "大キナ拍手ハ、他ノ難易度ニ\nトッテアリマス、王子。"]]}};
let easyLast = -1;
function easyLines() {
  if (presetNow() !== 'easy' || !S.won) return null; const t = ((window.KKo && KText.lang === 'ko' ? KKo.easy : EASYTXT[(window.KText && KText.lang) || 'en']) || EASYTXT.en)[MODE]; if (!t) return null;
  easyLast = easyLast < 0 ? Math.floor(Math.random() * t.length) : (easyLast + 1) % t.length; return t[easyLast];
}
// End of a run: the King comments in his own words (STRING.dat). The rules below are the original's own (FUN_00041520, A92)
function showResult() {
  resShown = true; $('bStop').style.display = 'none'; const KT = window.KText; if (!KT) return; saveRecord(); saveAlbum();
  const elapsed = S.frame / KSim.FPS, v = { goal: S.targetLabel || '', time: KT.fmtTime(elapsed), size: fmtDiam(S.diam) }, mm = Math.floor(S.diam * 10 + 1e-6), mis = play.mis, par = (mis.time_limit_n || [])[0];
  let names;
  if (MODE === 'story') names = S.won ? [PACK === 2 && LOCAL === 0 ? '=STORY_RES002' : 'STORY_RES01', elapsed > par ? 'STORY_RES02' : 'STORY_RES03'] : ['STORY_FAIL'];   // caught it: the King tells the time, then judges it against the par time (TIME_LIMIT_1[0])
  else if (MODE === 'exact') { const e = exactErr(); names = [e === 0 ? 'SIZE_RES03' : e > mis.exact_tol_mm ? 'SIZE_RES02' : 'SIZE_RES01']; v.size = fmtDiam(e === 0 || e <= mis.exact_tol_mm ? S.diam : S.goal); }   // [SIZE] is the player's size in SIZE_RES03 and the target in SIZE_RES02 ("to make the katamari [SIZE]"); spot on / outside the tolerance / inside it (MISSION_DATA_EXT) / outside the tolerance / inside it (MISSION_DATA_EXT)
  else if (MODE === 'eternal') names = ['ETER_RES'];
  else if (MODE === 'extra') { v.score = String(EX.score); names = ['EXTRA_RES0' + (EX.score < EXG_T[EXG][0] ? 1 : EX.score < EXG_T[EXG][1] ? 2 : EX.score < EXG_T[EXG][2] ? 3 : 4)]; }   // FUN_00041520, selectedMiniGame 1/2: <2000, <5500, <10000, more; 3: <15000, <50000, <90000, more (A158)
  else names = ['TIME_RES01', mm < mis.ta_goal_mm ? 'TIME_RES02' : 'TIME_RES03'];   // time attack: under the stage's size threshold or not
  { const e = easyLines(); if (e) names.push(e); }
  const said = kinDone;   // the goodbye and the Royal Rainbow were already shown inside the stage (A218)
  if (S.won && !said) names.unshift({ story: 'STORY_END', timeattack: 'TIME_END', exact: 'SIZE_END', eternal: 'ETER_END', extra: 'TIME_END' }[MODE], 'END_COM');   // the success path (FUN_00033544 > FUN_00033620) plays the mode's own two-line goodbye, then END_COM ("Royal Rainbow!", FUN_0004014c right after the goodbye) before the result; the failure path (FUN_0003342c) goes straight to STORY_FAIL (A93)
  const endN = S.won && !said ? KT.pages([names[0], names[1]], v).length : 0, pages = KT.pages(names, v);
  const fPage = [].concat(...names.map(n => Array.isArray(n) ? n : KT.group(n))).map(t => /(^|\n)F[1-9]/.test(t)); let res01 = false;   // the F1 line marker sets the dialog's value at +0x18; the result scene plays res_01 once, the first time that value is non-zero (FUN_000419c8, A172)
  $('res').style.display = 'block'; $('rRetry').style.display = $('rMenu').style.display = 'none';
  { const sc = $('rScore'), ln = []; if (MODE === 'extra') ln.push(String(EX.score)); else { if (MODE === 'story') ln.push(KT.fmtTime(elapsed)); ln.push(fmtDiam(S.diam)); if (MODE === 'exact') ln.push('(' + fmtDiam(S.goal) + ')'); ln.push(String(S.picked)); }   // the final score on the result screen, as the testers asked (2026-12-01): size, time, and the object total below it. The layout is mine
    sc.textContent = ''; for (const t of ln) { const d = document.createElement('div'); d.textContent = t; sc.appendChild(d); } sc.style.display = 'none'; }
  resLook(!S.won ? 'bad' : MODE === 'extra' ? 'extra' : 'win');
  const done = () => { $('rRetry').textContent = tr('Retry'); $('rRetry').style.display = $('rMenu').style.display = 'block'; };
  if (dlgRes) dlgRes.stop(); dlgRes = null; const talkNow = () => { if (!resShown) return; $('rDlg').style.visibility = ''; dlgRes = KT.dialog($('rDlg'), pages, done, i => { if (fPage[i] && !res01) { res01 = true; KSnd.se('KD_SE_res_01'); } if (fPage[i] || !fPage.includes(true) || i === pages.length - 1) $('rScore').style.display = 'block'; if (S.won && i === endN) { if (!said) KSnd.se('KD_SE_res_00'); setTimeout(() => { if (resShown) KSnd.bgm('KD_BGM_04'); }, said ? 0 : 2600); } }); }; if (S.won) talkNow(); else setTimeout(talkNow, 600);   // success: res_00 once the end dialog is over (A94)
  $('res').onclick = e => { if (dlgRes && !$('rDlg').contains(e.target) && !e.target.closest('button') && $('rRetry').style.display !== 'block') dlgRes.next(); };   // a tap anywhere goes on (A247)
  failSnd = !S.won;   // over_01 now, then the thunder of badStart, with the flash
}
$('rRetry').onclick = () => { failSnd = false; restartUI(); }; $('rMenu').onclick = () => { failSnd = false; location.href = 'menu.html?screen=stage&pack=' + PACK + '&mode=' + MODE0; };
if (window.KText) { KText.fit($('rbox')); KText.fit($('kinbox')); }
// which picture the result card shows: 'win' and 'extra' are the original's own (videos of John's Room and Kuma), 'bad' is the scene of a failed run, 'old' the standing King for the Galaga hand-over
function resLook(k) {
  $('rOld').style.display = k === 'old' ? 'block' : 'none'; $('rNew').style.display = k === 'old' || k === 'bad' ? 'none' : 'block'; $('rBad').style.display = k === 'bad' ? 'block' : 'none'; if (k === 'bad') badStart();
  $('rBg').style.backgroundImage = `url(ui/GAMEDT2x/${k === 'extra' ? 'GiEXRSLT' : 'GiRes00'}.png)`; $('rKing').style.backgroundImage = `url(ui/GAMEDT2x/${k === 'extra' ? 'GiEXRSOS' : 'GiRes01'}.png)`; $('rMini').style.display = MODE === 'extra' && EXG !== 2 ? 'none' : 'block';
  $('rScore').style.color = k === 'extra' ? '#7a3b00' : '#fff'; $('rScore').style.textShadow = k === 'extra' ? '0 1px 2px #fff' : k === 'bad' ? '0 0 3px #000, 0 1px 2px #000' : ''; $('rScore').style.top = k === 'bad' ? '152px' : '';   /* under his box, which is in the middle there */
  $('rDlg').classList.toggle('badK', k === 'bad'); const d = $('rDlg').style; d.visibility = k === 'bad' ? 'hidden' : ''; d.left = k === 'old' || k === 'bad' ? '240px' : ''; d.top = k === 'old' ? '136px' : k === 'bad' ? '75px' : '';
}

// ---- the failed run (class at 0x35984 of the original: setup, 0x35bcc: a step, 0x35ea0: drawing; video TZwm489i73g; A263): black, the King's face, the prince on his knees, rain. Every 1 to 5 s (the first after 2 s) a white flash with the King's body behind it, gone in 30 frames, and thunder.
// Places in the 480 x 320 picture, pictures twice that size. The rain is 50 lines in new random places each frame, from (x, y - 30) to (x - 20, y + 30)
let bad = null;
function badStart() {
  bad = { a: 0, t: 2 * KSim.FPS, n: 0, f: 0, acc: 0, last: performance.now(), in: 0 }; if (window.KData && !UI.RBAD) { for (const [k, u] of [['RBAD', 'ui/GAMEDT2x/GiResBad.png'], ['RCRY', 'ui/GAMEDT2x/GiOUJI2.png']]) KData.img(u).then(i => { UI[k] = i; }).catch(() => { }); }
  KSnd.se('KD_SE_over_01'); requestAnimationFrame(badLoop);
}
function badLoop(now) {
  if (!bad || !failSnd && bad.f > 2 || $('rBad').style.display === 'none') { bad = null; return; } requestAnimationFrame(badLoop);
  bad.acc = Math.min(bad.acc + (now - bad.last) / 1000 * KSim.FPS, 4); bad.last = now; if (bad.acc < 1) return;
  while (bad.acc >= 1) { bad.acc--; bad.f++; bad.in = Math.min(1, bad.in + 1 / 15); if (--bad.t < 0) { bad.a = 1; bad.t = KSim.FPS + Math.floor(Math.random() * 4 * KSim.FPS); KSnd.se(bad.n++ % 2 ? 'KD_SE_over_00_2' : 'KD_SE_over_00'); } else bad.a = Math.max(0, bad.a - 1 / 30); }
  const x = $('rBad').getContext('2d'), b = UI.RBAD, p = UI.RCRY, spr = (im, sx, sy, w, h, dx, dy, a) => { if (im && a > 0) { x.globalAlpha = a; x.drawImage(im, sx * 2, sy * 2, w * 2, h * 2, dx, dy, w, h); } };
  x.setTransform(2, 0, 0, 2, 0, 0); x.globalAlpha = 1; x.fillStyle = '#000'; x.fillRect(0, 0, 480, 320); x.globalAlpha = bad.a; x.fillStyle = '#fff'; x.fillRect(0, 0, 480, 320);
  spr(b, 1, 1, 240, 274, 120, 35, bad.a); spr(b, 1, 479, 480, 32, 0, 288, 1); spr(b, 241, 1, 49, 87, 210, 11, 1); spr(p, bad.f & 2 ? 184 : 123, 175, 60, 80, 210, 224, 1);
  x.globalAlpha = 0.6; x.strokeStyle = '#ccffff'; x.lineWidth = 0.5; x.beginPath(); for (let i = 0; i < 50; i++) { const u = Math.floor(Math.random() * 490), v = Math.floor(Math.random() * 350); x.moveTo(u, v - 30); x.lineTo(u - 20, v + 30); } x.stroke();
  if (bad.in < 1) { x.globalAlpha = 1 - bad.in; x.fillStyle = '#000'; x.fillRect(0, 0, 480, 320); } x.globalAlpha = 1;
}

// ---- the King inside the stage (A218), from the original's John's Room Story and Kuma videos: his head on a purple flower comes up over the stage, a pale blue box types the text, and in Story the target turns on a card.
// After a win he says goodbye, the Royal Rainbow comes out of his mouth, takes the ball, and the screen fades to the result picture. Sizes are in the 480 x 320 picture, times in seconds, both read from the videos at 5 and 6 frames a second
// The King's flower: seven soft petals that swell in turn, and the whole thing turns 4 degrees a frame, one round in 3 seconds (measured frame by frame in the John's Room story video, A259)
function kingBlob(x, cx, cy, t, flow) {
  if (flow <= 0) return; x.save(); x.globalAlpha = 0.92 * flow; x.translate(cx, cy); x.rotate(t * 2.13); x.beginPath(); const r0 = 50 * (0.45 + 0.55 * flow);
  for (let i = 0; i <= 84; i++) { const a = i / 84 * Math.PI * 2, r = r0 * (1 + 0.1 * Math.cos(7 * a - t * 2.2) + 0.035 * Math.sin(3 * a - t * 2.6)); x[i ? 'lineTo' : 'moveTo'](Math.cos(a) * r, Math.sin(a) * r); } x.clip();
  if (UI.KFLOW) x.drawImage(UI.KFLOW, -58, -58, 116, 116); else { x.fillStyle = '#3b1450'; x.fillRect(-60, -60, 120, 120); } x.restore();
}
function kingFace(x, cx, y, a, open) { if (a > 0 && UI.KFACE) { x.save(); x.globalAlpha = a; x.drawImage(UI.KFACE, open ? 64 : 0, 0, 64, 118, cx - 19.2, y, 38.5, 71); x.restore(); } }   // the mouth only opens for the rainbow, it does not move while he talks (same video)
const KINGTALK = !!qs.get('king') && !!window.KText;   // the menu asks for it; a direct stage link starts at once
let kin = null, kinDone = false, kinDlg = null;
const RBCOL = ['#ff0000', '#f7941d', '#ffe600', '#00ff00', '#0000ff', '#662d91', '#ff00ff'];
function kinOpen(o) { kin = Object.assign({ t: 0, ph: 'in', p: 0, flow: 0, face: 0, rb: 0, blk: 0 }, o); document.body.classList.add('kin'); $('kin').style.display = 'block'; $('kinDlg').style.display = $('kinTg').style.display = 'none'; touchDash = touchFlip = false; for (const k in keys) keys[k] = false; }
function kinClose() { if (kinDlg) { kinDlg.stop(); kinDlg = null; } kin = null; document.body.classList.remove('kin'); $('kin').style.display = 'none'; $('kinBlk').style.opacity = 0; }
function kinEnd() { const f = kin && kin.done; kinClose(); if (f) f(); }
function kinTalkOn() {
  $('kinDlg').style.display = 'flex'; if (kin.target) $('kinTg').style.display = 'block'; if (kinDlg) kinDlg.stop();
  kinDlg = KText.dialog($('kinDlg'), kin.pages, () => { kinDlg.stop(); kinDlg = null; $('kinDlg').style.display = $('kinTg').style.display = 'none'; kin.ph = kin.rainbow ? 'rain' : 'out'; kin.p = 0; }, null, kin.rbw);
}
// Skip at the end only skips the talk: the Royal Rainbow still comes (Nonny 2026-12-23, A259). A second press ends that too
function kinSkipIt() { if (!kin) return; if (kin.rainbow && kin.ph !== 'rain') { if (kinDlg) { kinDlg.stop(); kinDlg = null; } $('kinDlg').style.display = $('kinTg').style.display = 'none'; kin.flow = kin.face = 1; kin.ph = 'rain'; kin.p = 0; } else kinEnd(); }
$('kinSkip').onclick = e => { e.stopPropagation(); kinSkipIt(); }; $('kin').onclick = e => { if (kin && kinDlg && e.target !== $('kinSkip') && !$('kinDlg').contains(e.target)) $('kinDlg').click(); };
function kinIntro() {
  const KT = KText, g = KT.group('START_GAME'), c = KT.group('START_COM'), tl = play.mis.time_limit_n || [], v = { goal: KT.group('TARGET_ID')[LOCAL] || S.targetLabel || '', size: fmtDiam(S.goal) }; let l;
  if (MODE === 'story') { v.time = KT.fmtTime(tl[2] || 300); l = [g[LOCAL]].concat(c.slice(0, 4)); }
  else if (MODE === 'exact') l = [g[LOCAL]].concat(c.slice(6, 8));
  else if (MODE === 'eternal') l = [g[LOCAL]].concat(c.slice(8, 10));
  else if (MODE === 'extra') { v.time = KT.fmtTime(tl[1] || 180); l = [g[6]].concat(EXG === 3 ? c.slice(10, 11) : c.slice(10, 14)); }
  else { v.time = KT.fmtTime((TRIAL ? tl[1] : tl[3]) || 240); l = [g[LOCAL]].concat(c.slice(4, 6)); }
  kinOpen({ pages: KT.pages([l.filter(Boolean)], v), target: MODE === 'story' ? S.info[play.mis.target] : null, dark: LOCAL > 0,   /* the first stage of a pack shows the object, the others only its black shape (story videos of stages 1 to 6, A254) */ blk: 1, fadeIn: true });
}
function kinOutro() {
  const KT = KText, nm = { story: 'STORY_END', timeattack: 'TIME_END', exact: 'SIZE_END', eternal: 'ETER_END', extra: 'TIME_END' }[MODE], pages = KT.pages([nm, 'END_COM']);
  const raw = String(KT.group('END_COM')[0] || ''), a = raw.indexOf('#'), b = raw.indexOf('#', a + 1);
  $('bStop').style.display = 'none'; if (KSnd.preBgm) KSnd.preBgm(['KD_BGM_04']); kinOpen({ pages, rainbow: true, mini: true, rbw: a >= 0 && b > a ? { page: pages.length - 1, from: a, to: b - 1 } : null, done: () => { kinDone = true; showResult(); } });
}
function kinStep() {
  const k = kin, dt = paused ? 0 : Math.min(last_dt, 0.1); k.t += dt; k.p += dt; const cl = v => Math.max(0, Math.min(1, v));
  if (k.ph === 'in') { k.blk = k.fadeIn ? 1 - cl(k.p / 0.3) : 0; k.flow = cl((k.p - 0.15) / 0.45); k.face = cl((k.p - 0.55) / 0.5); if (k.p > 1.25) { k.ph = 'talk'; k.p = 0; kinTalkOn(); } }
  else if (k.ph === 'out') { k.flow = 1 - cl((k.p - 0.15) / 0.4); k.face = 1 - cl(k.p / 0.35); if (k.p > 0.6) { kinEnd(); return; } }
  else if (k.ph === 'rain') {   // out in 1.0 s, back in 1.0 s, then black in 0.6 s
    if (!k.snd && k.p > 0.15) { k.snd = true; KSnd.se('KD_SE_res_00'); }
    k.rb = k.p < 0.15 ? 0 : k.p < 1.15 ? (k.p - 0.15) : k.p < 1.3 ? 1 : cl(1 - (k.p - 1.3) / 1.0); if (k.p > 1.15) k.gone = true; k.blk = cl((k.p - 2.4) / 0.6); if (k.p > 3.05) { kinEnd(); return; }
  }
  $('kinBlk').style.opacity = k.blk;
  const cv = $('kinCv'), x = cv.getContext('2d'); x.setTransform(2, 0, 0, 2, 0, 0); x.clearRect(0, 0, 480, 320);
  // While he explains the stage the head goes 10 up and down and the flower 5, one round in 36 frames; at the goodbye both stand still (measured frame by frame in the John's Room story video, A257)
  const bob = k.rainbow || k.t < 0.55 ? 0 : Math.sin((k.t - 0.55) / 1.2 * Math.PI * 2), cx = 240, cy = 53 + 5 * bob, fy = 13.3 + 10 * bob;
  kingBlob(x, cx, cy, k.t, k.flow); kingFace(x, cx, fy, k.face, k.rb > 0);
  if (k.rb > 0) {   // the seven bands of GiRB_T from the mouth to past the lower edge, with the wavy soft end of the picture
    const ax = cx, ay = 67, len = 262 * k.rb, half = 0.96 * len; x.save();
    for (let i = 0; i < 7; i++) { const u0 = -1 + i * 2 / 7, u1 = u0 + 2 / 7, end = len * (1 - 0.05 * Math.sin((i + 0.5) * 1.9)); const gr = x.createLinearGradient(0, ay, 0, ay + end); gr.addColorStop(0, RBCOL[i]); gr.addColorStop(0.86, RBCOL[i]); gr.addColorStop(1, RBCOL[i] + '00');
      x.fillStyle = gr; x.beginPath(); x.moveTo(ax, ay); x.lineTo(ax + u0 * half, ay + len * 1.05); x.lineTo(ax + u1 * half + 0.4, ay + len * 1.05); x.closePath(); x.fill(); } x.restore();
  }
}

// ---- dust kicked up by the ball (GiFx03, small soft puffs), and a picture over the ball when things fall off. Original sprites, my timing (A66) ----
const puffs = []; let bang = 0, airT = 0;
function addPuff(x, y, z, vx, vy, vz, size, life) { if (puffs.length < 90) puffs.push({ p: [x, y, z], v: [vx, vy, vz], s: size, t0: performance.now(), life }); }
function burst(n) { const R = KSim.radius(S); for (let i = 0; i < n; i++) { const a = Math.random() * 6.283; addPuff(S.pos[0] + Math.cos(a) * R * 0.8, S.pos[1] - R * 0.9, S.pos[2] + Math.sin(a) * R * 0.8, Math.cos(a) * R * 1.2, R * 0.5 + Math.random() * R * 0.4, Math.sin(a) * R * 1.2, R * (0.35 + Math.random() * 0.25), 500 + Math.random() * 300); } }
function spawnDust(over) {
  if (!S || over) return; const R = KSim.radius(S), sp = S.speed, vmax = KSim.tableParams(S).speed;
  if (S.cw && S.cw.on) { airT = 0; return; }                              // wall climb: no landing puff
  if (!S.grounded) { airT++; return; }
  if (airT > 6) { burst(Math.min(14, 4 + airT / 3)); KSnd.se('KD_SE_game_07'); } airT = 0;   // landing after a fall or a ramp. The engine sets LandingSe when the fly time reaches 0.1 of 70 frames, i.e. 7 frames, and plays id 0x0d = game_07 (A101)
  if (sp < vmax * 0.5) return;
  const k = Math.min(1, (sp / vmax - 0.5) / 1.2) * (S.dash ? 1.6 : 0.8); if (Math.random() > k) return;
  const dx = S.v[0] / sp, dz = S.v[1] / sp, side = (Math.random() - 0.5) * R;
  addPuff(S.pos[0] - dx * R * 0.7 - dz * side, S.pos[1] - R * 0.95, S.pos[2] - dz * R * 0.7 + dx * side, -dx * sp * 8 + (Math.random() - 0.5) * R, R * 0.35, -dz * sp * 8 + (Math.random() - 0.5) * R, R * (0.25 + Math.random() * 0.2), 450 + Math.random() * 300);
}
function projPt(x, y, z) { const m = G.vp; if (!m) return null; const w = m[3] * x + m[7] * y + m[11] * z + m[15]; if (w < 0.05) return null; return { x: (m[0] * x + m[4] * y + m[8] * z + m[12]) / w * 0.5 + 0.5, y: 0.5 - (m[1] * x + m[5] * y + m[9] * z + m[13]) / w * 0.5, w }; }
function drawPuffs(W, H, now) {
  if (!UI.FX3 || OFF('puffs')) return; const bp = projPt(S.pos[0], S.pos[1], S.pos[2]), bw = bp && bp.w;
  for (let i = puffs.length - 1; i >= 0; i--) {
    const q = puffs[i], age = now - q.t0; if (age >= q.life) { puffs.splice(i, 1); continue; }
    const dt = last_dt || 0.016; q.v[1] -= 0.5 * dt * KSim.radius(S) * 4; for (let k = 0; k < 3; k++) q.p[k] += q.v[k] * dt; { const f = Math.pow(0.96, dt * 60); q.v[0] *= f; q.v[2] *= f; }
    const f = age / q.life, a = projPt(q.p[0], q.p[1], q.p[2]), b = projPt(q.p[0], q.p[1] + q.s * (1 + f), q.p[2]); if (!a || !b) continue;
    const sz = Math.abs(b.y - a.y) * H * 1.3, near = bw ? Math.min(1, (a.w / bw - 0.4) / 0.3) : 1; if (sz < 1 || near <= 0) continue;   // a puff that passes the camera covered the whole screen for a frame (Tom's video bgBRp-jkc0Q, A254): it fades out on the way to the camera
    hx.save(); hx.globalAlpha = 0.55 * (1 - f) * Math.min(1, f * 8) * near; hx.drawImage(UI.FX3, 0, 0, 32, 32, a.x * W - sz / 2, a.y * H - sz / 2, sz, sz); hx.restore();
  }
}
// a crash that shakes things off: Nonny's star (2026-12-23, A242, A247). It used to be GiHAND, which is the clock's needle
function drawBang(W, H, now) {
  const age = now - bang, im = UI.CRASH; if (!im || age > 900) return; const sc = G.ballScr; if (!sc) return;
  const k = Math.min(1, age / 140), pop = k < 1 ? 1 + 0.4 * Math.sin(k * Math.PI) : 1, fade = age > 650 ? 1 - (age - 650) / 250 : 1, h = H * 0.2 * pop, w = h * im.width / im.height, bob = Math.sin(age / 90) * H * 0.006;
  hx.save(); hx.globalAlpha = fade; hx.drawImage(im, sc.x * W - w / 2, (sc.y - sc.r) * H - h * 1.05 + bob, w, h); hx.restore();
}
// ---- effects on the 2D layer: speed lines while dashing (GiFx01), a ring when something sticks (GiFx02). Original sprites, my timing (A63) ----
const rings = []; let fxDash = 0;
function drawFx() {
  const sc = G.ballScr, W = hudc.width, H = hudc.height, now = performance.now(), over = S.won || lost;
  fxDash = (S.dash && !over && S.speed > 0.1) ? Math.min(1, fxDash + 0.12) : Math.max(0, fxDash - 0.08);
  if (fxDash > 0 && UI.FX1 && qs.get('lines') === '1') {   // off by default: testers say the original shows no lines on dash (2026-12-17, A186); ?lines=1 brings my old speed lines back
    hx.save(); hx.globalAlpha = 0.5 * fxDash;
    for (let k = 0; k < 16; k++) {
      const side = k % 2 ? 1 : -1, spread = ((k * 0.6180339) % 1) * 0.26, x = 0.5 + side * (0.26 + spread) , ph = ((now / 260 + k * 0.37) % 1), y = ph * 1.3 - 0.15, len = H * (0.22 + 0.1 * ((k * 0.37) % 1));
      hx.drawImage(UI.FX1, 0, 0, 32, 32, x * W - W * 0.01, y * H - len / 2, W * 0.02, len);
    }
    hx.restore();
  }
  drawPuffs(W, H, now); drawBang(W, H, now);
  if (sc && UI.FX2) for (let i = rings.length - 1; i >= 0; i--) {
    const r = rings[i], p = (now - r.t0) / 420; if (p >= 1) { rings.splice(i, 1); continue; }
    const sz = H * sc.r * 2 * (1.05 + 0.9 * p); hx.save(); hx.globalAlpha = 0.75 * (1 - p); hx.globalCompositeOperation = 'lighter';
    hx.drawImage(UI.FX2, 0, 0, 64, 64, sc.x * W - sz / 2, sc.y * H - sz / 2, sz, sz); hx.restore();
  }
}
function hud() {
  drawHud();
  if (S && G.ready) drawFx();
  if (!S) return;
  if (warp) drawWarp();
  if (toast) { drawToast(); toast.t -= last_dt * KSim.FPS; if (toast.t <= 0) toast = null; } else toastVoice(false);   // counted in game time, not per drawn frame, so a 120 Hz screen does not run it twice as fast (A173, P3)
  if (warp && (S.won || lost)) { warp = null; if (KSnd.talk) KSnd.talk(false); }   // the run ended while the King was still sorry
  if (kin) kinStep(); else if ((S.won || lost) && !resShown) { if ((S.won || MODE === 'story') && KINGTALK && !kinDone) kinOutro();   /* a failed run gets the goodbye and the Royal Rainbow too (video TZwm489i73g, A263) */ else showResult(); }
}

// Royal Warp (the Amore preset, Nonny's idea from Katamari Damacy REROLL): when the ball falls out of the map the screen goes dark with the King's head and a title, then the ball is back and the King's head sits above it with a dark speech bubble that types out a line. The wording is mine
// The first two are the King's own Royal Warp lines as Nonny quoted them (2026-12-22); the rest are mine in the same breezy, apologetic voice, and so are all the translations
const WARPTXT = {
  en: [{ title: "Royal Warp!", lines: ["Tada! That was the Royal Warp.", "The katamari just slipped right through.", "Many apologies. Good, good, and goodbye."] }, { title: "Oh! Oh dear...", lines: ["Sorry, We are sorry. What you saw was the Royal Warp.", "Slipped right through solid ground. That is so embarrassing.", "Carry on, Prince."] }, { title: "Whoops!", lines: ["Whoops! There was a hole there.", "Who put a hole there? Was it Us?", "It was Us. Sorry, sorry. Roll on!"] }, { title: "Up We Go!", lines: ["Up, up, and there you are!", "The ground let go of you. How rude of it.", "We gave it a stern look. All better now."] }, { title: "Royal Warp! Again!", lines: ["Ta-da! Did you enjoy the ride?", "We meant to do that. Mostly.", "Fine, We did not. Off you go, Prince."] }, { title: "Nobody Saw That", lines: ["Nobody saw that. Did anybody see that?", "Falling off the Earth, honestly. So embarrassing.", "Let Us never speak of it. Bye-bye!"] }, { title: "Caught You!", lines: ["Got you! Our reflexes are magnificent.", "The world has edges. We keep forgetting.", "Pardon Us. Now, roll, roll, roll!"] }, { title: "Our Mistake", lines: ["Oh, was that floor not finished?", "Our mistake. We got distracted by Our own reflection.", "So sorry. So handsome. Carry on."] }],
  fr: [{"title": "Téléportation royale !", "lines": ["Tada ! C'était la téléportation royale.", "Le katamari est passé tout droit au travers.", "Mille excuses. Bien, bien, et au revoir."]}, {"title": "Oh ! Oh là là...", "lines": ["Pardon, nous sommes désolé. C'était la téléportation royale.", "Passer à travers le sol, comme c'est gênant.", "Continuez, Prince."]}, {"title": "Oups !", "lines": ["Oups ! Il y avait un trou.", "Qui a mis un trou là ? Serait-ce nous ?", "C'était nous. Pardon, pardon. Roulez !"]}, {"title": "Et hop, on remonte !", "lines": ["Hop, hop, et vous voilà !", "Le sol vous a lâché. Quel malpoli.", "Nous l'avons regardé sévèrement. Tout va mieux."]}, {"title": "Encore la téléportation !", "lines": ["Tada ! Le voyage vous a plu ?", "C'était voulu. Enfin, presque.", "Bon, non, pas du tout. Allez, filez, Prince."]}, {"title": "Personne n'a rien vu", "lines": ["Personne n'a rien vu. Quelqu'un a vu ?", "Tomber de la Terre, franchement. Quelle honte.", "N'en parlons plus jamais. Salut !"]}, {"title": "Attrapé !", "lines": ["Nous vous tenons ! Nos réflexes sont magnifiques.", "Le monde a des bords. Nous l'oublions toujours.", "Pardonnez-nous. Et maintenant, roulez, roulez !"]}, {"title": "Notre faute", "lines": ["Oh, ce sol n'était pas terminé ?", "Notre faute. Nous admirions notre reflet.", "Vraiment désolé. Vraiment beau. Continuez."]}],
  de: [{ title: "Königlicher Warp!", lines: ["Tada! Das war der Königliche Warp.", "Das Katamari ist einfach durchgerutscht.", "Tausendmal Verzeihung. Gut, gut, und auf Wiedersehen."] }, { title: "Oh! Ojemine...", lines: ["Verzeihung, es tut uns leid. Das war der Königliche Warp.", "Mitten durch den festen Boden. Wie peinlich.", "Mach weiter, Prinz."] }, { title: "Hoppla!", lines: ["Hoppla! Da war ein Loch.", "Wer hat da ein Loch gemacht? Etwa wir?", "Das waren wir. Verzeihung. Roll weiter!"] }, { title: "Und hoch mit dir!", lines: ["Hoch, hoch, und schon bist du da!", "Der Boden hat dich losgelassen. Wie unhöflich.", "Wir haben ihn streng angesehen. Alles wieder gut."] }, { title: "Schon wieder ein Warp!", lines: ["Tada! War die Reise schön?", "Das war Absicht. Größtenteils.", "Na gut, war es nicht. Ab mit dir, Prinz."] }, { title: "Das hat niemand gesehen", lines: ["Das hat niemand gesehen. Oder etwa doch?", "Von der Erde fallen, also wirklich. Wie peinlich.", "Reden wir nie wieder davon. Tschüss!"] }, { title: "Gefangen!", lines: ["Hab dich! Unsere Reflexe sind prächtig.", "Die Welt hat Ränder. Das vergessen wir immer.", "Verzeih uns. Und jetzt roll, roll, roll!"] }, { title: "Unser Fehler", lines: ["Oh, war der Boden noch nicht fertig?", "Unser Fehler. Wir haben unser Spiegelbild bewundert.", "Es tut uns so leid. Wir sind so schön. Mach weiter."] }],
  es: [{ title: "¡Teletransporte real!", lines: ["¡Tachán! Ese fue el teletransporte real.", "El katamari se coló de lado a lado.", "Mil disculpas. Bien, bien, y adiós."] }, { title: "¡Oh! Ay, ay...", lines: ["Perdón, lo sentimos. Eso fue el teletransporte real.", "Atravesar el suelo firme. Qué vergüenza.", "Sigue, Príncipe."] }, { title: "¡Ups!", lines: ["¡Ups! Ahí había un agujero.", "¿Quién puso ahí un agujero? ¿Fuimos nosotros?", "Fuimos nosotros. Perdón, perdón. ¡A rodar!"] }, { title: "¡Arriba!", lines: ["¡Arriba, arriba, y ya estás!", "El suelo te soltó. Qué maleducado.", "Lo miramos muy serios. Ya está mejor."] }, { title: "¡Otra vez el teletransporte!", lines: ["¡Tachán! ¿Te gustó el viaje?", "Fue a propósito. Más o menos.", "Bueno, no lo fue. Anda, vete, Príncipe."] }, { title: "Nadie vio nada", lines: ["Nadie vio eso. ¿Alguien vio eso?", "Caerse de la Tierra, de verdad. Qué vergüenza.", "No hablemos nunca más de ello. ¡Adiosito!"] }, { title: "¡Te tenemos!", lines: ["¡Te tenemos! Nuestros reflejos son magníficos.", "El mundo tiene bordes. Siempre se nos olvida.", "Perdónanos. Y ahora, ¡a rodar, a rodar!"] }, { title: "Culpa nuestra", lines: ["Oh, ¿ese suelo no estaba terminado?", "Culpa nuestra. Mirábamos nuestro reflejo.", "Lo sentimos tanto. Somos tan guapos. Sigue."] }],
  it: [{"title": "Teletrasporto reale!", "lines": ["Tadà! Quello era il teletrasporto reale.", "La katamari è passata dritta dall'altra parte.", "Mille scuse. Bene, bene, e arrivederci."]}, {"title": "Oh! Oh cielo...", "lines": ["Scusa, mi dispiace. Quello era il teletrasporto reale.", "Passare attraverso il terreno solido. Che imbarazzo.", "Continua, Principe."]}, {"title": "Ops!", "lines": ["Ops! Lì c'era un buco.", "Chi ha messo lì un buco? Sono stato io?", "Sono stato io. Scusa, scusa. Rotola!"]}, {"title": "Su, su!", "lines": ["Su, su, ed eccoti qua!", "Il terreno ti ha mollato. Che maleducato.", "L'ho guardato male. Ora va meglio."]}, {"title": "Ancora il teletrasporto!", "lines": ["Tadà! Ti è piaciuto il viaggio?", "L'ho fatto apposta. Più o meno.", "E va bene, no. Vai pure, Principe."]}, {"title": "Nessuno ha visto niente", "lines": ["Nessuno ha visto niente. Vero?", "Cadere dalla Terra, davvero. Che imbarazzo.", "Non parliamone mai più. Ciao ciao!"]}, {"title": "Preso!", "lines": ["Preso! I miei riflessi sono magnifici.", "Il mondo ha dei bordi. Me ne scordo sempre.", "Perdonami. E adesso rotola, rotola!"]}, {"title": "Colpa mia", "lines": ["Oh, quel pavimento non era finito?", "Colpa mia. Ammiravo il mio riflesso.", "Mi dispiace tanto. Sono così bello. Continua."]}],
  ja: [{"title": "ロイヤルワープ！", "lines": ["ジャジャーン！", "今ノガ、ロイヤルワープデス。", "塊、スルット抜ケチャイマシタ。", "ゴメンゴメン。ハイハイ、サヨウナラ。"]}, {"title": "アラ、アララ…", "lines": ["ゴメンネ、王様ゴメンネ。", "今ノガ、ロイヤルワープデス。", "固イ地面ヲスリ抜ケルナンテ、", "ハズカシイ！続ケテネ、王子。"]}, {"title": "オットット！", "lines": ["オット！穴、開イテマシタ。", "誰ガ開ケタノ？王様？", "王様デシタ。ゴメンゴメン。転ガセ！"]}, {"title": "ヨイショ！", "lines": ["ヨイショ、ヨイショ、ハイ到着！", "地面ガ手ヲ離スナンテ、失礼デス。", "王様、ニランデオキマシタ。モウ大丈夫。"]}, {"title": "マタ、ロイヤルワープ！", "lines": ["ジャジャーン！旅ハ楽シカッタ？", "ワザトデス。ダイタイハ。", "ウソデス。ホラ行ケ、王子ヨ。"]}, {"title": "誰モ見テナイ", "lines": ["誰モ見テナイヨネ？見テナイヨネ？", "地球カラ落チルナンテ、ハズカシイ。", "コノ話、モウオシマイ。バイバーイ！"]}, {"title": "ツカマエタ！", "lines": ["ツカマエタ！王様ノ反射神経、スゴーイ！", "世界ニハ端ガアルノデス。ツイ忘レマス。", "許シテネ。サア、転ガセ転ガセ！"]}, {"title": "王様ノセイデス", "lines": ["アレ、ソノ床、マダ未完成ダッタ？", "王様ノセイデス。鏡ニ見トレテマシタ。", "ゴメンネ。美シスギテ。続ケテネ。"]}],
};
let warpLast = -1;   // Royal Warp picks one of the King lines at random, never the same one twice in a row
// lines of a text at most maxW wide: between words, and in Japanese between any two letters, but not before a closing mark
function wrapText(x, text, maxW) {
  const out = []; for (const para of text.split('\n')) { let cur = ''; for (const w of para.match(/[\u3000-\u9fff\uff00-\uffef][\u3001\u3002\uff01\uff1f\u30fc\uff0c\uff09\u300d\u2026]*|[^\s\u3000-\u9fff\uff00-\uffef]+|\s+/g) || []) { if (cur && x.measureText((cur + w).trimEnd()).width > maxW) { out.push(cur.trimEnd()); cur = w.trimStart(); } else cur += w; } out.push(cur.trimEnd()); } return out;
}
function drawWarp() {
  const x = hx, D = hx.getTransform().a || 1, W = $('hud').width / D, H = $('hud').height / D, tv = (window.KKo && KText.lang === 'ko' ? KKo.warp : WARPTXT[(window.KText && KText.lang) || 'en']) || WARPTXT.en, tx = tv[warp.v % tv.length], k = last_dt * KSim.FPS;
  warp.t += k; KSnd.talk && KSnd.talk(warp.ph === 1 ? false : warp.t / 1.5 < tx.lines.join('\n').length); const fh = H * 0.2, fw = fh * 64 / 118, line = tx.lines.join('\n');
  if (warp.ph === 1) {
    const a = Math.min(1, warp.t / 12, (54 - warp.t) / 12 + 0.0); x.save(); x.globalAlpha = Math.max(0, Math.min(1, a)); x.fillStyle = '#05030f'; x.fillRect(0, 0, W, H);
    if (UI.KFACE) x.drawImage(UI.KFACE, 0, 0, 64, 118, W / 2 - fw / 2, H * 0.28 + Math.sin(warp.t * 0.2) * fh * 0.04, fw, fh);
    const fs = Math.round(H * 0.045); x.font = `bold ${fs}px sans-serif`; x.textAlign = 'center'; x.fillStyle = '#fff'; x.fillText(tx.title.slice(0, Math.floor(warp.t / 1.2)), W / 2, H * 0.28 + fh + fs * 1.6); x.restore();
    if (warp.t >= 54) { warp.ph = 2; warp.t = 0; }
    return;
  }
  // his words in the same pale blue box as everywhere else (Nonny 2026-12-24, A265), in the 480 x 320 picture
  const typed = Math.floor(warp.t / 1.5), total = line.length, a = Math.min(1, (total * 1.5 + 90 - warp.t) / 20), u = Math.min(W / 480, H / 320), lh = 16;
  if (a <= 0) { warp = null; KSnd.talk && KSnd.talk(false); return; }
  x.save(); x.translate((W - 480 * u) / 2, (H - 320 * u) / 2); x.scale(u, u); x.globalAlpha = a; x.font = '13px KRound, "Arial Rounded MT Bold", system-ui, sans-serif'; const rows = wrapText(x, line, 320), bw = Math.max(140, ...rows.map(r => x.measureText(r).width)) + 20, bh = Math.max(67, rows.length * lh + 14), bx = 240 - bw / 2, by = 160;
  if (UI.KFACE) x.drawImage(UI.KFACE, 0, 0, 64, 118, 240 - 19.2, 81, 38.5, 71);
  x.fillStyle = 'rgba(148,192,232,.8)'; x.beginPath(); x.roundRect ? x.roundRect(bx, by, bw, bh, 8) : x.rect(bx, by, bw, bh); x.moveTo(236, by); x.lineTo(240, by - 14); x.lineTo(244, by); x.fill();
  x.fillStyle = '#fff'; x.textAlign = 'left'; x.textBaseline = 'middle'; x.shadowColor = '#12284ecc'; x.shadowBlur = 2 * u; x.shadowOffsetY = u; let k2 = typed; rows.forEach((l, i) => { x.fillText(l.slice(0, Math.max(0, k2)), bx + 10, by + bh / 2 + (i - (rows.length - 1) / 2) * lh); k2 -= l.length + 1; }); x.restore();
}

// The in-game message (FUN_000341a0): the King on his flower at the upper left, over the size, and a pale blue box beside him that types the text with his voice. Places and times from the John's Room Time Attack video at "1 minute remaining" (A259):
// flower 0.4 s, face 0.4 s, box from 1.1 s, text from 1.9 s at 15 letters a second, the box goes 2.2 s after the last letter. Plain messages with no head stay centred.
let toastTalk = false;
function toastVoice(on) { if (on !== toastTalk) { toastTalk = on; if (KSnd.talk) KSnd.talk(on); } }
function drawToast() {
  const cv = $('hud'), x = cv.getContext('2d');
  if (toast.face && UI.KFACE) {
    const e = (toast.t0 - toast.t) / 30, left = toast.t / 30, cl = v => Math.max(0, Math.min(1, v)), u = Math.min(cv.width / 480, cv.height / 320), n = Math.floor((e - TOASTX / 30) * 15), len = toast.text.length;
    x.save(); x.scale(u, u); x.shadowBlur = 0; const out = cl(left / 0.35); kingBlob(x, 46, 73, e, cl(e / 0.4) * out); kingFace(x, 46, 35, cl((e - 0.4) / 0.4) * out, false);
    const ba = cl((e - 1.1) / 0.4) * cl((left - 0.35) / 0.2); if (ba > 0) {
      const fs = 13, lh = 16; x.font = `${fs}px KRound, "Arial Rounded MT Bold", system-ui, sans-serif`; const maxW = Math.max(120, cv.width / u - 170 - 70), lines = wrapText(x, toast.text, maxW);
      const bw = Math.max(140, ...lines.map(l => x.measureText(l).width)) + 20, bh = Math.max(67, lines.length * lh + 14), bx = 160, by = 47; x.globalAlpha = ba; x.fillStyle = 'rgba(148,192,232,.8)'; x.beginPath(); x.roundRect ? x.roundRect(bx, by, bw, bh, 8) : x.rect(bx, by, bw, bh); x.fill();
      x.fillStyle = '#fff'; x.textAlign = 'left'; x.textBaseline = 'middle'; x.shadowColor = '#12284ecc'; x.shadowBlur = 2 * u; x.shadowOffsetY = u; let k = Math.max(0, n); lines.forEach((l, i) => { x.fillText(l.slice(0, Math.max(0, k)), bx + 10, by + bh / 2 + (i - (lines.length - 1) / 2) * lh); k -= l.length + 1; });
    }
    x.restore(); toastVoice(n >= 0 && n < len && left > 0.4); return;
  }
  const a = Math.min(1, toast.t / 30, toast.t0 ? (toast.t0 - toast.t) / 30 : 1), fs = Math.round(cv.height * 0.035);
  x.save(); x.globalAlpha = a; x.font = `bold ${fs}px sans-serif`; x.shadowColor = '#000c'; x.shadowBlur = 6; x.fillStyle = '#fff'; x.textAlign = 'center'; toast.text.split('\n').forEach((ln, k) => x.fillText(ln, cv.width / 2, cv.height * (0.2 + 0.045 * k))); x.restore();
}

function tFrame() { return MODE === 'extra' && EXG === 2 && EX && EX.freezeF !== undefined ? EX.freezeF : S.frame; }   // Kuma: the timer stops when the Heihachi statue is touched (tester, A186)
function frame(now) {
  requestAnimationFrame(frame);
  if (!G.ready) return;
  const dt = Math.min((now - last) / 1000, 0.25); last = now; last_dt = dt;
  if (paused || talk) { acc = 0; toastVoice(false); if (warp && KSnd.talk) KSnd.talk(false); return; }
  helpStep(dt);
  acc += dt; const stepDt = 1 / KSim.FPS;
  const inp = MODE === 'extra' && EXG === 3 && GAL ? galRead() : readInput();
  let n = 0;
  while (acc >= stepDt && n < 5) {
    prevPos = S.pos.slice(); prevYaw = S.yaw; camMark();
    const over = S.won || lost;
    if (over) { if (S.won) camStep(); princeAnim(false); }   // the pull-back of the camera and the prince go on, nothing else (Nonny 2026-12-23, A259)
    if (kin) { acc -= stepDt; n++; continue; }   // the King is speaking inside the stage: nothing moves
    if (warp && warp.ph === 1) { acc -= stepDt; n++; continue; }   // Royal Warp: the world stands still while the screen is dark
    if (over && !(MODE === 'extra' && EXG === 2 && (overN = (overN || 0) + 1) <= 90)) { acc -= stepDt; n++; G.frames++; continue; }   // the stage is over (time up, goal cleared, caught): the sim and the timer stop at once (testers 2026-12-10, A180). Kuma keeps 3 s of zero-input rolling so the ball slows and settles after the statue
    if (MODE === 'extra' && !over) exPre();
    KSim.step(S, over || (EXG === 2 && EX.hit) ? { L: 0, R: 0 } : MODE === 'extra' && EXG === 3 && GAL ? galInp(inp) : inp); if (MODE === 'extra' && EXG === 3 && GAL) galFix(); camStep();
    let gotPick = false;
    for (const ev of S.events) { if (ev.type === 'spin') KSnd.se('KD_SE_game_09'); else if (ev.type === 'dash') KSnd.se('KD_SE_game_10'); }   // SND_SE_SPIN (id 15) on the stroke that starts the wheel spin, SND_SE_DASH (id 16) on the one that starts the dash (OujiDash.cppi, A101, A120)
    for (const ev of S.events) {                                             // sound cues (guesses: ASSUMPTIONS P23)
      if (ev.type === 'pickup') gotPick = true;
      if (ev.type === 'pickup') collect(ev.name);
      if (ev.type === 'pickup' && MODE === 'extra') exPick(ev.name);
      if (ev.type === 'pickup') { const i = S.info[ev.name]; if (i) lastPick = { label: i.label || ev.name, info: i }; }
      if (ev.type === 'pickup') { pulse = Math.min(1, pulse + 0.6); if (rings.length < 6) rings.push({ t0: performance.now() }); }   // the core pops out a little when something sticks (A61)
      if (ev.type === 'pickup') { const i = S.info[ev.name], cs = i && i.catch_se; if (cs) { const f = catchSeFile(STAGE, cs[2]); activeCatch = OPT.quiet ? null : { se: f, every: cs[4] || 300, next: S.frame + (cs[4] || 300) }; if (f) KSnd.se('KD2_SE_mono_' + String(f).padStart(2, '0')); } }   // requestMonoSe at the catch, then catchSE every N frames while it is the active one (A53)
      else if (ev.type === 'crush') KSnd.se(S.diam * 10 < 1000 ? 'KD_SE_game_03' : 'KD_SE_game_04');   // reqCrush (FUN_00045cb8): id 9 under 1 m, id 10 from 1 m (A99, A100)
      else if (ev.type === 'crumble') { KSnd.se(S.diam * 10 < 1000 ? 'KD_SE_game_05' : 'KD_SE_game_06'); bang = performance.now(); }   // reqCrumble (FUN_00045cf4): id 11 under 1 m, 12 from 1 m (A99)
      else if (ev.type === 'flip') { KSnd.se('KD_SE_game_13'); burst(10); }   // Jump180 start plays sound id 0x13 = game_13 (FUN_00025e30, A101)
      else if (ev.type === 'brake') { if (!(MODE === 'extra' && EXG === 3)) KSnd.se('KD_SE_game_12'); }   // no skid sound in Galaga (tester, A173)
      else if (ev.type === 'ibitsu' && (ev.len - 1) / 1.5 >= 0.3) KSnd.se('KD_SE_game_11');   // gYm_SeGameReq_Ibitsu (FUN_00021d94): SND_SE_IBITSU = id 0x11 = game_11 when (lump length - R) / (2.5 R - R) >= _IBITSU_RATE 0.30 as a lump rock starts (A148)
      else if (ev.type === 'splash') KSnd.se('KD_SE_game_29');   // SND_SE_SPLASH = id 28 = game_29: first frame in water while flying (KatamariHit.cppi sReaction, A101, A139)   // SND_SE_BRAKE = id 0x12 = game_12 (FUN_0001ee7c, A101)
      else if (ev.type === 'won') { KSnd.stopBgm(); KSnd.se('KD_SE_game_20'); }   // end of a successful run: the end whistle (id 0x51 = game_20); res_00 comes after the King's end dialog (A94)
    }
    if (gotPick && !(MODE === 'extra' && EXG === 1)) KSnd.se(MODE === 'extra' && EXG === 2 ? 'kuma_dm_s_0' + (1 + Math.floor(Math.random() * 3)) : 'KD_SE_game_0' + Math.floor(Math.random() * 3));   // Pac-Man has its own pick-up sounds (FUN_0001446c); Tekken picks one of ids 53 to 55 (MonoHit.cppi SND_SE_TEKKEN07 to 09)   // MonoHit: when anything was picked up this frame, one of SND_SE_CATCH0..2 (ids 6 to 8 = game_00 to game_02) at random (A99)
    if (activeCatch && !over && S.frame >= activeCatch.next) { if (activeCatch.se) KSnd.se('KD2_SE_mono_' + String(activeCatch.se).padStart(2, '0')); activeCatch.next = S.frame + activeCatch.every; }   // the original repeats the object's own sound every N frames while it sits on the ball (MonoMain catchSE)
    if (S.events.some(e => e.type === 'recover')) { prevPos = S.pos.slice(); prevYaw = S.yaw; prevR = null; cam.yaw = S.yaw; cam.ready = false; if (OPT.royalwarp) { let v; do v = Math.floor(Math.random() * WARPTXT.en.length); while (v === warpLast); warpLast = v; warp = { ph: 1, t: 0, v }; } else toast = { t: 2 * KSim.FPS, text: tr('Back on the map') }; }   // fell out of the map: respawn at the recover point (A56)
    if (!over && isFinite(S.timeLimit) && S.timeLimit * KSim.FPS - S.frame <= 30 * KSim.FPS && S.frame % KSim.FPS === 0) KSnd.se('KD_SE_game_19');   // last 30 seconds: a 1 s sound (id 0x19, game_19) is restarted whenever it is not playing (A94)
    if (isFinite(S.timeLimit) && S.timeLimit > 60 && S.frame === Math.round((S.timeLimit - 60) * KSim.FPS) && window.KText) toast = bannerToast(KText.clean(KText.group('REMAIN_1MIN')[0]));   // "1 minute remaining", from FUN_00024xxx: shown when the remaining-frames counter hits 60 s (A93)
    if (MODE === 'extra' && !over) exTick();
    if (!over && tFrame() / KSim.FPS >= S.timeLimit) { if (MODE === 'timeattack' || MODE === 'extra') { S.won = true; KSnd.stopBgm(); KSnd.se('KD_SE_game_20'); } else { lost = true; KSnd.stopBgm(); } }   // time attack: running out the clock is how the run ends (sCheckTime), story: failed (A92)
    if (!over) princeAnim(Math.abs(inp.L) > 0.2 || Math.abs(inp.R) > 0.2);
    spawnDust(over);
    acc -= stepDt; n++; G.frames++;
  }
  if (n === 5) acc = 0;
  draw(Math.min(acc / stepDt, 1)); echoCapture();
  hud();
}

(async function init() {
  const task = window.KLoad ? KLoad.begin('Loading stage', { expect: 8, cover: true }) : NOLOAD;
  try {
    await KD.ready; play = await KD.json(`data/${STAGE}/play.json?v=40`); if (MODE === 'extra' && EXG === 1) MAZE = await KD.json('data/S007/maze.json?v=1'); if (MODE === 'extra' && EXG === 3) GALD = await KD.json('data/S021/galaga.json?v=2'); task.step(2); if (window.KText && !(window.__noText)) { try { await KText.load(); KText.setPack(PACK); if (KText.lang !== 'en') { const nm = await KText.names(STAGE); for (const k in nm || {}) if (play.info[k]) { play.info[k].labelEn = play.info[k].label; play.info[k].label = nm[k]; } } }   // object names in the chosen language (MONONAME.dat, A95)
         catch (e) { G.err.push('text ' + e.message); } } task.step(1);
    mg = await loadGroup(STAGE, 'map', task); og = await loadGroup(STAGE, 'obj', task);
    try { const cg = await loadGroup('common', 'core', task); ball = makeBallCore(cg, parseInt(STAGE.slice(1), 10)); } catch (e) { G.err.push('core ' + e); ball = makeBall(); }
    try { ou = await loadGroup('common', 'ouji', task); } catch (e) { G.err.push('ouji ' + e); }
    task.grow(Object.keys(IMGS).length); await loadUI(task);
    task.label('Setting up the stage'); task.grow(3); await new Promise(r => setTimeout(r, 30)); task.step(1);   // let the bar paint before the blocking part
    restart(); task.step(2); if (KINGTALK) kinIntro(); G.ready = true; $('load').style.display = 'none';
  } catch (e) { G.err.push(String(e)); $('load').textContent = 'load failed: ' + e; }
  task.end();
  requestAnimationFrame(t => { last = t; frame(t); });
})();

// ---- pause menu and tester report ----
// The catch rule is the one open question that changes the stage 1 feel (A48), so testers can flip it here. It reloads the page with ?catch=goal or without it.
function reportText() {
  const now = performance.now(); const fps = Math.round(1000 / Math.max(1, last_dt * 1000));
  return ['Katamari Re-Amore report', 'url: ' + location.href, 'stage: ' + STAGE + '  mode: ' + MODE + '  catch: ' + (qs.get('catch') || 'default'),
    'time: ' + (S.frame / KSim.FPS).toFixed(1) + ' s of ' + (S.timeLimit === Infinity ? 'no limit' : S.timeLimit) + '  diameter: ' + fmtDiam(S.diam) + '  goal: ' + fmtDiam(S.goal),
    'picked: ' + S.picked + '  layer: ' + S.layer + '  pos: ' + S.pos.map(v => v.toFixed(1)).join(', ') + '  target: ' + (S.targetLabel || 'none'),
    'fps ~' + fps + '  window: ' + innerWidth + 'x' + innerHeight + '  touch: ' + ('ontouchstart' in window), 'ua: ' + navigator.userAgent].join('\n');
}
$('bStop').style.display = MODE === 'exact' || MODE === 'eternal' ? 'block' : 'none'; $('bStop').textContent = tr(MODE === 'exact' ? 'Stop with this size' : 'Stop rolling');   // a visible way to end Exact Size and Eternal, under the size gauge (tester); it asks the same question as the pause menu (A93)
// the on screen Stop button asks on its own card (tester 2026-12-20). The wording is mine
const YESNO = { en: ['Are you sure?', 'Yes', 'No'], fr: ['Êtes-vous sûr ?', 'Oui', 'Non'], de: ['Bist du sicher?', 'Ja', 'Nein'], it: ['Sei sicuro?', 'Sì', 'No'], es: ['¿Seguro?', 'Sí', 'No'], ja: ['よろしいですか？', 'はい', 'いいえ'] };
// a test button for the Royal Warp: drops the ball below the map. Pause menu switch (Warp button) or ?testwarp=1. Remove before the final release
function syncWarpBtn() {
  if (!document.body) return; let b = $('bWarp'); const on = !!OPT.warpbtn || !!qs.get('testwarp');
  if (on && !b) { b = document.createElement('button'); b.id = 'bWarp'; b.textContent = tr('Warp (test)'); b.style.cssText = 'position:fixed;left:10px;top:50%;z-index:4;background:#ffd24a;color:#222;border:0;border-radius:8px;padding:10px 14px;font:inherit;font-size:14px'; b.onclick = () => { b.blur(); if (S && S.recover && !paused && !warp && !S.won && !lost) S.pos[1] = -S.recover[0] - 1; }; document.body.appendChild(b); }
  if (b) b.style.display = on ? 'block' : 'none';
}
// the pause menu is in pause.js (A251)
let helpT = 0; try { if (localStorage.getItem('kl_helped')) $('help').style.display = 'none'; } catch (e) { }   // the keys are shown until the ball has rolled for 8 s once on this device; after that they are in the pause menu, under Controls
function helpStep(dt) { if (helpT < 0 || !S || S.speed < 0.2 * S.diam / 10) return; helpT += dt; if (helpT > 8) { helpT = -1; $('help').style.display = 'none'; try { localStorage.setItem('kl_helped', '1'); } catch (e) { } } }
function applyOptSim() { syncWarpBtn(); if (document.body) document.body.classList.toggle('keeptouch', !!OPT.keeptouch); if (!S) return; S.climbLock = !!OPT.climb; S.climbFast = !!OPT.climbfast; S.convMul = OPT.convfast ? 4 : 1; S.dashRefill = !!OPT.refill; S.dashInf = !!OPT.dashinf; S.noCrumble = !!OPT.nocrumble; S.soft = presetNow() !== 'classic'; S.gatePass = !!OPT.gatepass; }


// ---- achievements, mini-game items and the album (MonoHit.cppi, A114) ----
// Picking up a mono whose id STARTS WITH one of the pack's 14 achievement ids (strncmp on the id's length) for the first time shows ACHIEVEMENT; the pack's own extra id (PACMAN, TEKKENKUMA, GALAGA) shows UNLOCK_EX once.
// The ids and their order are the strings in the binary (AchievementIDs; 14 per pack, the last being COMPLETEPACKn which is not a pickup). The original gates the achievement on Game Center and shows the King's dialog; the port shows the same text as a banner and keeps the state in localStorage
const ACH_IDS = [['CARD', 'CHECKBOARD', 'SKULL', 'MANTANKEN_D', 'SALE', 'COFFIN', 'CHINAMENU', 'KIRIN', 'SPACEDOG', 'CHAKURIKU', 'GRANGE', 'SEADRA', 'BERRY'],
  ['MASCOT', 'MONOCYCLE', 'MANHOLE', 'OBELISK', 'BEEFBONE', 'BIGMONEY', 'REDBEANS', 'SHERIFF', 'ROSETTA', 'SHIP06', 'TAXFREE', 'COLTOWER', 'FISH04_D'],
  ['GREETING', 'PICTUREBOOK', 'TOOTHFAIRY', 'MANBALLOON_D', 'WOLFMAN', 'JACK02', 'GUARD', 'TABLESOCCER', 'HOTDOGSHOP', 'TURKEY', 'GASBAG', 'CHERRY', 'BOSSGALAGA']], EXTRA_ID = ['PACMAN', 'TEKKENKUMA', 'GALAGA'];
const runItems = {};                                        // what is stuck on the ball this run, by label (the album keeps it when the stage is cleared)
function colLoad() { try { const c = JSON.parse(localStorage.getItem('kam_col') || '{}'); c.ach = c.ach || {}; c.extra = c.extra || [0, 0, 0]; c.alb = c.alb || {}; return c; } catch (e) { return { ach: {}, extra: [0, 0, 0], alb: {} }; } }
function colSave(c) { try { localStorage.setItem('kam_col', JSON.stringify(c)); } catch (e) {} }
function collect(name) {
  const inf = S.info[name], lab = (inf && (inf.labelEn || inf.label)) || name; runItems[lab] = (runItems[lab] || 0) + 1;
  const KT = window.KText; if (!KT) return; const c = colLoad(); let msg = null;
  if (name.startsWith(EXTRA_ID[PACK - 1]) && !c.extra[PACK - 1]) { c.extra[PACK - 1] = 1; msg = KT.clean(KT.group('UNLOCK_EX')[0] || ''); }
  for (const id of ACH_IDS[PACK - 1]) { if (!name.startsWith(id) || c.ach[id]) continue; if (id === 'GUARD' && STAGE_N !== 18) continue;   // index 34 only counts in stage 17 (0-based), as the original does
    c.ach[id] = 1; if (!msg) msg = KT.clean(KT.group('ACHIEVEMENT')[0] || ''); }
  if (msg) { colSave(c); toast = bannerToast(msg); }
}
function saveAlbum() { if (!S.won) return;   // every mode counts: the result builder (FUN_00040e20) calls the album update (FUN_000413b4) whatever the mode (A127). Whether a failed Story run counts is not known, so only finished runs are kept
  const c = colLoad(), a = c.alb[STAGE] = c.alb[STAGE] || {}; for (const k in runItems) a[k] = Math.max(a[k] || 0, runItems[k]); colSave(c); }

// Mode text lines (the Amore preset): my own wording, translations are drafts. The original draws nothing here in Time Attack and Eternal
const MODETXT = { en: { timeattack: 'Grow large within the time limit', eternal: 'No goals, roll to your heart\u2019s content' }, fr: { timeattack: "Grandissez avant la fin du temps", eternal: "Pas d'objectif, roulez à votre guise" }, de: { timeattack: "Wachse groß, bevor die Zeit abläuft", eternal: "Keine Ziele, roll einfach, wie du willst" }, es: { timeattack: "Hazte grande antes de que acabe el tiempo", eternal: "Sin objetivos, rueda a tu antojo" }, it: { timeattack: "Fatti grande prima che finisca il tempo", eternal: "Niente obiettivi, rotola come ti pare" }, ja: { timeattack: "時間内に大きく成長しよう", eternal: "目標はなし、思いっきり転がろう" } };
function modeTxt() { const L = (window.KText && KText.lang) || 'en', t = (window.KKo && L === 'ko' ? KKo.modetext : MODETXT[L]) || MODETXT.en; return t[MODE] || ''; }

// ---- records (localStorage, per stage and mode): best clear time for story, biggest ball for the other two ----
function saveRecord() {
  if (OPT.minute) { if (MODE === 'story' && S.won) { try { const rec = JSON.parse(localStorage.getItem('kam_rec') || '{}'); (rec[STAGE] = rec[STAGE] || {}).cleared = true; localStorage.setItem('kam_rec', JSON.stringify(rec)); } catch (e) { } } return; }   // it still opens the next stage (A269: in Easy, where the minute is on, it did not). A run with the extra minute is not comparable with the original's records
  try {
    const rec = JSON.parse(localStorage.getItem('kam_rec') || '{}'), r = rec[STAGE] = rec[STAGE] || {}, el = S.frame / KSim.FPS;
    if (MODE === 'story') { if (S.won && (!r.story || el < r.story)) { r.story = Math.floor(el * 100 + 1e-6) / 100; r.newBest = true; } r.cleared = r.cleared || !!S.won; }
    else if (MODE === 'exact') { const e = exactRaw(); if (r.exactMm === undefined || e < r.exactMm) { r.exactMm = e; r.exactTol = play.mis.exact_tol_mm; r.exactPerfect = !!(OPT.perfect && e > 0 && e <= perfMm()); r.newBest = true; } }   // the Records keep the real miss (tester 2026-12-09: the result said 44cm2mm and Records said plus or minus 0); the Perfect label is kept with the record
    else if (MODE === 'extra') { if (!r.score || EX.score > r.score) { r.score = EX.score; r.newBest = true; } }
    else {   // biggest ball. R2-34: builds before A180 stored the size rounded up to the next mm (248.65 as 248.7), so an old best could sit 1 mm above what the result screen says. A record without the floor stamp is healed by any run that matches it within 1 mm
      const k = TRIAL ? 'trial' : MODE, f = Math.floor(S.diam * 10 + 1e-6) / 10, o = r[k], stamp = 'fl_' + k, heal = o && !r[stamp] && f >= o - 0.1 - 1e-9;
      if (!o || f > o + 1e-9 || heal) { r[k] = f; r.newBest = f > (o || 0) + 1e-9 || !o; }
      if (o ? (f > o + 1e-9 || heal) : true) r[stamp] = 1;
    }
    localStorage.setItem('kam_rec', JSON.stringify(rec)); return r.newBest;
  } catch (e) { return false; }
}

// ---- extra stages (A158): S007 Pac-Man, S014 Tekken, S021 Galaga run as ordinary stages with a score instead of a size ----
// The judgment thresholds, the Pac-Man rules (pacman.js, A160) and the Tekken score rules and tables are the binary's (FUN_00041520, FUN_00052bb8, FUN_00052d48, tables at 0x89d00 and 0x89d94).
const EXG = { S007: 1, S014: 2, S021: 3 }[STAGE] || 0, EXG_T = [null, [2000, 5500, 10000], [2000, 5500, 10000], [15000, 50000, 90000]];
const TEK_CATS = [4, 8, 12, 13, 18, 22], TEK_MIN = [8, 8, 8, 10, 10, 10];   // the code's mono name indexes 5, 9, 0xd, 0xe, 0x13, 0x17 are MONOLIST position + 1 (the Heihachi statue is 0x1a there and 25 in the list): mushroom, grapes, beehive, rabbit, fish, boar
const TEK_DOUBLE = [[400, 0, 1], [800, 0, 2], [1000, 1, 2], [1600, 1, 3], [1200, 2, 1], [1600, 2, 3], [2000, 2, 5], [2000, 4, 2], [2400, 5, 2], [3200, 5, 1], [4800, 5, 3], [6400, 5, 4]];
const TEK_TRIPLE = [[1600, 0, 1, 3], [3200, 0, 2, 1], [4000, 1, 2, 3], [4800, 2, 1, 3], [8000, 4, 2, 1], [9600, 5, 2, 1], [12800, 5, 1, 3]];
let EX = { score: 0, chain: 0, chainT: -999, dots: 0, hit: false, techs: [] }, MAZE = null, PAC = null, GALD = null, GAL = null;
function exInit() { if (EXG === 1) S.noWallCrumble = true;   // Pac-Man: a wall hit never shakes dots off, only a ghost does (testers, 2026-12-09)
  if (EXG === 2) { const ks = Object.keys(play.info); S.keepKinds = new Set(TEK_CATS.map(i => ks[i])); }   // Tekken: the six trick items never fall off the ball (tester, P10)
  EX = { score: 0, chain: 0, chainT: -999, dots: S.objs.filter(o => o.n === 'COCKIE' || o.n === 'PCOCKIE').length, hit: false, techs: [], waka: false, musicAt: -1, tek: [0, 0, 0, 0, 0, 0] }; if (EXG === 1 && MAZE) pacInit(); if (EXG === 3 && GALD) galInit(); }
function exHud() { return tr('Score') + ': ' + EX.score + (EXG === 1 && !OPT.pachud ? '   ' + tr('Dots left') + ': ' + pacRemain() : ''); }
// ---- Pac-Man (FUN_00050a4c per frame before the step, FUN_00050698 after it, FUN_000508c8 at the start) ----
// The objects are the stage's own list in the binary's order (Pacman::LAYOUT_*): 0..3 ghosts, 4..7 frightened, 8..11 frightened and flashing, 12..15 eyes, 16..20 fruit, 21..24 power pellets, 25..27 the three Pac-Man models
const PAC_LAYOUT = ['MRED', 'MBLUE', 'MORANGE', 'MPINK', 'MIJIKE', 'MIJIKE', 'MIJIKE', 'MIJIKE', 'MIJIKEB', 'MIJIKEB', 'MIJIKEB', 'MIJIKEB', 'MIJIKE_EYE', 'MIJIKE_EYE', 'MIJIKE_EYE', 'MIJIKE_EYE', 'APPLE', 'BERRY', 'CHERRY', 'MELON', 'ORANGE', 'PCOCKIE', 'PCOCKIE', 'PCOCKIE', 'PCOCKIE', 'PACMAN', 'PACMAN2', 'PACMAN3'];
const pacDot = o => (o.n === 'COCKIE' || o.n === 'PCOCKIE');
function pacRemain() { let n = 0; for (const o of S.objs) if (pacDot(o) && o.state === 'map' && !o.stopped) n++; return n; }   // FUN_00050498: on the map, not hidden, not thrown off and stopped
function xshow(o, on) { if (o.state === 'map' && !on) { o.state = 'xhid'; o.ppos = null; } else if (o.state === 'xhid' && on) { o.state = 'map'; o.ppos = null; } }   // the original's hidden flag (+0xc): drawn, hit and picked only when clear
function pacInit() {
  const O = S.objs; PAC = KPac.create(MAZE, (Math.random() * 4294967296) >>> 0);
  PAC_LAYOUT.forEach((n, i) => { if (!O[i] || O[i].n !== n) G.err.push('pacman layout ' + i + ' ' + (O[i] && O[i].n)); });
  for (let i = 0; i < 16; i++) O[i].noPick = i < 4 || i >= 12;   // MonoHit.cppi: ghost objects are only tested while powered, and only the frightened ones are ever shown then
  for (let i = 16; i <= 20; i++) xshow(O[i], false);
  for (let i = 25; i <= 27; i++) { O[i].noPick = true; xshow(O[i], false); }   // the models are drawn in place of the ball core (A160)
  S.pickRaw = true; S.noClimbAll = true;   // sCheckHitMono returns true at once, sCheckClimbWall and sCheckClimbMono return 0 (MonoHit.cppi, KatamariHit.cppi)
  pacPlace(); EX.musicAt = 4 * KSim.FPS; KSnd.se('s00');   // the intro jingle (id 30, FUN_0002d244 for stage index 6) runs 4 s, then the music (FUN_00045964 id 0x22)
}
function pacPlace() {
  const O = S.objs, sh = KPac.shown(PAC);
  PAC.ghosts.forEach((g, i) => { const q = KPac.pose(PAC, g); for (const j of [i, i + 4, i + 8, i + 12]) { const o = O[j]; if (o.state !== 'map' && o.state !== 'xhid') continue; o.ppos = o.state === 'map' ? o.pos.slice() : null; o.pos[0] = q.x; o.pos[2] = -q.z; o.rot = eulY(q.face + Math.PI); o.top = o.pos[1] + o.hi[1]; } });   // + pi: rendered from four sides, the eyes were on the back in 12 of 12 samples (testers 2026-12-10, A181)
  for (let j = 0; j < 16; j++) xshow(O[j], sh[j]);
}
function pacPlay(n) { if (PAC.mus !== n) { PAC.mus = n; KSnd.bgm(n); } }   // FUN_000454cc: asking for the track that is already loaded changes nothing
// FUN_00045964(id 0x22): nothing happens while the current mini-game track id is 0x22 (34); otherwise the loop is picked by the dot count (48, 96, 144, 192, 240 and over: back to 0x22) and its id is kept. FUN_0004595c clears the id.
// So once the first loop plays the music only steps up after a power pellet's music has ended, as in the binary
function pacTierCall() { if (PAC.cur === 34) return; const c = PAC.cookies, id = c < 48 ? 34 : c < 96 ? 35 : c < 144 ? 36 : c < 192 ? 37 : c < 240 ? 38 : 34; PAC.cur = id; pacPlay('s' + String(id - 30).padStart(2, '0')); }
function pacTierReset() { PAC.cur = 0; pacTierCall(); }
function pacDrop() {   // FUN_00050790: 20% of the attached pac-dots come off, 10 points each are taken off the score
  const att = S.objs.filter(o => o.n === 'COCKIE' && o.state === 'ball'); if (!att.length) return;
  const k = KPac.dropCount(att.length); PAC.score -= KPac.PTS[0] * k; let left = k;   // the first one is thrown before the count is tested, so at least one comes off
  for (const o of att) { o.stopLand = true; o.dropped = true; KSim.crumbleOne(S, S.attached.indexOf(o), 1.0); KSnd.se('KD_SE_game_05'); if (--left < 1) break; }
}
function pacPre() {
  const O = S.objs, P = PAC;
  if (Math.abs(Math.trunc(S.pos[2])) <= 16 && (S.pos[0] < -KPac.TUNNEL || S.pos[0] >= KPac.TUNNEL)) {   // the side tunnel: out of one end, in at the other, turned to face the maze (FUN_000509fc)
    const left = S.pos[0] < 0; S.pos[0] = left ? 140 : -140; S.yaw = left ? -1.57 : 1.57; prevPos = S.pos.slice(); prevYaw = S.yaw; prevR = null; cam.yaw = S.yaw; cam.ready = false;
  }
  if (P.stun === 0) {
    P.blinkOff = false; let hit = false;
    for (let i = 0; i < 4; i++) if (KPac.touch(P, i, S.pos, O[i].pos)) hit = true;
    if (hit) { KSnd.se('s15'); P.stun = KPac.STUN; S.ctrlOff = KPac.STUN; pacDrop(); }   // id 45; 3 s without control and without pick-ups (Ouji s16NoCtrlTime, KatamariHit.cppi)
  } else { P.stun--; P.blinkOff = (Math.trunc(P.stun / 10) & 1) === 1; }
  S.noPick = P.stun > 0;
  for (let i = 0; i < 4; i++) { const ev = KPac.stepGhost(P, P.ghosts[i]); if (ev === 'home' && P.fright > KSim.FPS) pacPlay('s09'); }   // eyes arrived: the frightened music comes back if more than a second is left (FUN_0005129c, id 0x27)
  pacPlace();
  for (let i = 0; i < 4; i++) P.pel[i] = O[21 + i].state !== 'map' && O[21 + i].state !== 'xhid';   // FUN_000504f8
}
function pacPost() {
  const O = S.objs, P = PAC; let fresh = false;
  for (let i = 0; i < 4; i++) if (!P.pel[i] && O[21 + i].state !== 'map' && O[21 + i].state !== 'xhid') { xshow(O[17 + i], true); KPac.powerUp(P); fresh = true; pacPlay('s09'); }   // FUN_000500a8: a pellet is gone: the matching fruit appears (BERRY, CHERRY, MELON, ORANGE; the APPLE never does), 20 s of fright
  if (P.stun === 0 && !fresh && KPac.tick(P) === 'end') pacTierReset();   // FUN_00050698: the frightened timer ran out
  if ((P.lastCount || 0) < P.cookies && P.fright === 0) pacTierCall();   // the same function: the dot count rose and no pellet is active
  P.lastCount = P.cookies;
  for (let i = 0; i < 8; i++) { const o = O[4 + i]; if (o.state !== 'ball') continue;   // a frightened ghost was picked up: the bonus, out of the ball, back as eyes (FUN_0005011c)
    const k = S.attached.indexOf(o); if (k >= 0) S.attached.splice(k, 1); const j = S.ibiList.indexOf(o); if (j >= 0) S.ibiList.splice(j, 1); S.picked--; o.state = 'xhid'; o.ppos = null;
    KPac.eat(P); P.ghosts[i % 4].st = 2; pacPlay('s10'); }
  EX.score = P.score + P.mscore;
  if (EX.musicAt >= 0 && S.frame >= EX.musicAt) { EX.musicAt = -1; pacTierReset(); }
}
function exPre() { if (EXG === 1 && PAC) pacPre(); if (EXG === 3 && GAL) galPre(); }
function exPick(name) {
  if (EXG === 2 && EX.tek) { const k = TEK_CATS.indexOf(Object.keys(play.info).indexOf(name)); if (k >= 0) EX.tek[k]++; }   // cumulative trick item counts (P10: the HUD count never goes down)
  if (EXG === 1 && PAC) {
    const k = KPac.NAMES.indexOf(name); if (k >= 0) PAC.score += KPac.PTS[k];   // FUN_0005054c
    if (name === 'COCKIE') { PAC.cookies++; KSnd.se(EX.waka ? 's12' : 's11'); EX.waka = !EX.waka; }   // FUN_0001446c: ids 0x29 and 0x2a alternate
    else if (k >= 2) KSnd.se('s03');   // fruit: id 0x21
  }
}
// Time bonus (A186): the original's 24750 point run (Kuma video, 2 min 36 s of the 300 s limit) is the tricks' 17600 plus 143 whole seconds left times 50. One data point; the rule is read from it, not from the binary
function tekTimeBonus() { const lim = S.timeLimit; if (!isFinite(lim)) return 0; return Math.floor(Math.max(0, lim - tFrame() / KSim.FPS)) * 50; }
function tekScore() {   // ExTekken::calcScore (the original counts the monos attached at the end; the trick items never fall off here, so the pickup counts are the same)
  const cnt = EX.tek ? EX.tek.slice() : [0, 0, 0, 0, 0, 0];
  const t = []; for (let n = 0; n < 3; n++) { let best = -1, run = 0; for (let i = 0; i < 6; i++) { if (cnt[i] >= run && cnt[i] >= TEK_MIN[i]) { best = i; run = cnt[i]; } } if (best < 0) break; t.push(best); cnt[best] = 0; }
  let sc = 0; for (const k of t) sc += Math.floor(2 ** k * 200);
  const tri = TEK_TRIPLE.find(r => r[1] === t[0] && r[2] === t[1] && r[3] === t[2]);
  const d = tri ? null : TEK_DOUBLE.find(r => r[1] === t[0] && r[2] === t[1]); if (tri) sc += tri[0]; else if (d) sc += d[0];
  EX.techs = t; EX.bonus = tri ? 3 : d ? 2 : 0; return sc;
}
// ---- Galaga (S021): the enemy flow is galaga.js (A161). The monos are the T-set instances in the binary's order: 0 to 19 BOSSGALAGA, 20 to 27 GALBOSS, 28 to 55 GOEI, 56 to 67 TONBO, 68 to 119 GALAGA, 120 to 123 ENEMYSHOT, 124 on beam and capture models, which are never shown here
function galInit() {
  const O = S.objs; if (O.length < 149) { G.err.push('galaga: ' + O.length + ' monos'); return; }
  for (let i = 0; i < O.length; i++) { O[i].noPick = i >= 120; if (i >= 120) O[i].catchMm = 0; xshow(O[i], false); }   // the bullets, the beam and the capture models are never solid: the beam model was a 16 cm wide wall that kept the ball outside the 10 cm capture range (tester 2026-12-17, A186)
  S.pickRaw = true; S.noClimbAll = true;
  const ctx = {
    show: (i, on) => xshow(O[i], on),
    place: (i, x, z, a) => { const o = O[i]; if (o.state !== 'map' && o.state !== 'xhid') return; o.ppos = o.state === 'map' ? o.pos.slice() : null; o.pos[0] = x; o.pos[2] = -z; o.rot = eulY(-a); },   // eulerView turns the other way from the path angle (the path heading is (sin a, cos a) in world x and z), so ships point along their motion (tester 2026-12-07, A177)
    att: i => O[i].state === 'ball',
    drop: f => galDrop(f),
    // tractor beam (A164): BOSSBEAM[0] is mono 0x7c, the three TRACTOR monos 0x88 to 0x8a, one CAPTAMA (0x8b + beam) hangs behind a boss that carries captured things
    beamPlace: (x, z) => { const o = O[124]; xshow(o, true); o.ppos = null; o.pos[0] = x; o.pos[2] = -z; o.rot = eulY(Math.PI); o.sc = 1; },
    beamOff: () => { for (const i of [124, 136, 137, 138]) xshow(O[i], false); },
    tractor: (x, z) => { for (const i of [137, 138, 136]) { const o = O[i]; xshow(o, true); o.ppos = null; o.pos[0] = x; o.pos[2] = -z; o.rot = eulY(0); o.sc = 0.5; } },
    cap: (i, x, z, sc) => { const o = O[139 + i]; if (!o) return; if (sc <= 0) { xshow(o, false); return; } xshow(o, true); o.ppos = null; o.pos[0] = x; o.pos[2] = -z; o.rot = eulY(0); o.sc = sc; },
    attCount: () => S.attached.filter(o => o.state === 'ball').length,
    attached: () => { const keys = Object.keys(play.info); return S.attached.filter(o => o.state === 'ball').map(o => ({ mono: O.indexOf(o), type: keys.indexOf(o.n) + 1 })); },
    takeOff: mono => { const o = O[mono], k = S.attached.indexOf(o); if (k < 0) return; KSim.takeOff(S, k); const sl = GAL.slots.find(q => q.mono === mono); if (sl) { sl.dropped = true; sl.lives = 0; } o.state = 'xhid'; o.pos[0] = 1000; o.pos[2] = -1000; },   // FUN_00054b48: hidden and parked at 1000, 1000
    release: list => { const R = KSim.radius(S); for (const mono of list) { const o = O[mono], a = Math.random() * Math.PI * 2; o.state = 'map'; o.stopped = false; o.vel = null; o.ppos = null; o.pos = [S.pos[0] + Math.cos(a) * R * 0.8, 2.851, S.pos[2] + Math.sin(a) * R * 0.8]; o.rot = eulY(a); o.rotHome = o.rot; o.top = o.pos[1] + o.hi[1]; } }   // FUN_00053cf4: back at the ball with a random turn, free to be picked up again
  };
  GAL = KGal.create(GALD, ctx, 1); EX.started = false;
}
function galRead() {   // OujiCtrlGalaga_GetMoveParam: only left and right, a dead zone of 0.3, power (|input| - 0.3) / 0.7, no dash and no U-turn
  let x = (keys.ArrowRight || keys.KeyD ? 1 : 0) - (keys.ArrowLeft || keys.KeyA ? 1 : 0); const p = pads.S; if (p) x = (p.x - p.ox) / PAD_R; x = Math.max(-1, Math.min(1, x));
  const pw = Math.abs(x) < 0.3 ? 0 : (Math.abs(x) - 0.3) / 0.7;
  return { L: pw, R: pw, side: pw ? Math.sign(x) * (GALROLL() ? -1 : 1) : 0, pw, dash: false, flip: false };
}
// Galaga: he walks round the ball to the side away from the push, about 34 degrees at a full push and there within 5 frames, and he is back under the ball as soon as the stick is let go (136040 points video, hoL553PoUCA at 53.8 s, read frame by frame, A234)
let galSwing = 0;
function galInp(inp) { const w = 0.6 * (inp.side || 0) * Math.max(0, Math.min(1, (Math.abs(inp.pw) - 0.35) / 0.45)); galSwing = w && Math.sign(w) === Math.sign(galSwing || w) ? galSwing + Math.max(-0.15, Math.min(0.15, w - galSwing)) : 0; if (inp.side) S.yaw = inp.side > 0 ? Math.PI / 2 : -Math.PI / 2; return { fwd: inp.pw, turn: 0, dash: false, flip: false }; }   // the ball walks sideways: the prince turns to the side for the step, then the camera yaw (0) comes back
function galFix() {   // FUN_00055338: x between -70 and 70, z fixed at -60
  S.yaw = 0; if (S.pos[0] > KGal.PLAYER_X) { S.pos[0] = KGal.PLAYER_X; if (S.v[0] > 0) S.v[0] = 0; } else if (S.pos[0] < -KGal.PLAYER_X) { S.pos[0] = -KGal.PLAYER_X; if (S.v[0] < 0) S.v[0] = 0; }
  S.pos[2] = -60; S.v[1] = 0;
  if (GAL && GAL.lockX !== null) { const dx = GAL.lockX - S.pos[0]; S.pos[0] += Math.sign(dx) * Math.min(Math.abs(dx), Math.max(Math.abs(dx) * 0.12, 0.4)); S.v[0] = 0; }   // held in the beam at its x: it is drawn in to the beam centre in a few frames instead of jumping there (tester 2026-12-10, 'pushes sideways instead of grabbing'; the speed is a guess, A180)
  if (GAL && GAL.pushX !== null && GAL.lockX === null) { const dx = GAL.pushX - S.pos[0]; S.pos[0] += Math.sign(dx) * (Math.abs(dx) <= 4 ? Math.abs(dx) : Math.max(Math.abs(dx) * 0.6, 2)); if (S.v[0] * dx < 0) S.v[0] = 0; }   // R2-29: a used beam acts as a soft wall at its edge: a ball that rolls in is put back on the edge, one that was under it when the beam came on is pushed out in a few frames (the speed is a guess)
  if (GAL) { const keys = Object.keys(play.info); const v = KGal.virt(GAL, ty => { const i = play.info[keys[ty - 1]]; return i ? i.boxvol * i.add_ratio : 0; }); KSim.setVvol(S, v * (S.addRows && S.addRows.length ? KSim.interpRows(S.addRows, S.diam, 1) : 1)); }   // virtual volume of the captured enemies (FUN_000533b8 times the add-volume ratio, FUN_0001de50)
}
function galScore() { const keys = Object.keys(play.info); return KGal.score(GAL, S.attached.filter(o => o.state === 'ball').map(o => keys.indexOf(o.n) + 1)); }
function galDrop(f) {   // FUN_00054618: a shot throws off 20% of what is attached (at least one), picked at random; the thrown enemies are out of the game (they stop, and a stopped mono is not displayed)
  const att = S.attached.filter(o => o.state === 'ball' && S.objs.indexOf(o) < 143); const n = att.length; if (!n) return;
  let k = Math.max(Math.floor(n * f), 1); for (let i = att.length - 1; i > 0; i--) { const j = Math.floor(Math.random() * (i + 1)); [att[i], att[j]] = [att[j], att[i]]; }
  for (const o of att.slice(0, k)) { const sl = GAL.slots.find(q => q.mono === S.objs.indexOf(o)); if (sl) { sl.dropped = true; sl.lives = 0; } o.stopLand = true; KSim.crumbleOne(S, S.attached.indexOf(o), 1.0); }
}
// The King speaks between Galaga stages (A168): the start text index is stage % 7 + galaga stage - 1 (FUN_00041520 area, text group at 0x8783e), so pack 3's START_GAME entries 6, 7 and 8 are the stage 1, 2 and 3 lines
// ("Next is Stage 2. Concentrate!"). The port shows entries 7 and 8 over the King screen at the stage hand-over, with the game held, then starts the stage banner
function kingTalk(idx, done) {
  const KT = window.KText; if (!KT) { done(); return; }
  if (KINGTALK) { const c = KT.group('START_COM'); kinOpen({ pages: KT.pages([[KT.group('START_GAME')[idx] || ''].concat(idx === 7 ? c.slice(11, 13) : c.slice(13, 15))]), done }); return; }   // stage 2 warns about the beam, stage 3 is the last one: each block of START_COM3 ends with the '$' marker
  resLook('old');
  talk = true; $('rRetry').style.display = $('rMenu').style.display = 'none'; $('res').style.display = 'block'; $('rScore').style.display = 'none';
  const pages = KT.pages([[KT.group('START_GAME')[idx] || '']]);
  if (dlgRes) dlgRes.stop();
  dlgRes = KT.dialog($('rDlg'), pages, () => { dlgRes.stop(); $('res').style.display = 'none'; talk = false; done(); });
}
function galPre() {
  if (!EX.started) { EX.started = true; KSnd.se('galaga_11'); EX.banner = { n: 1, f: S.frame }; }   // stage intro, id 0x43
  for (const o of S.objs) if (o.ppos && !o.vel && !o.path && o.state === 'map') o.ppos = null;   // a ship that has stopped is not placed again, so its old position has to go or it slides into its place again on every frame (the shaking ships, tester clip 2026-12-19, A217)
  KGal.step(GAL, { x: S.pos[0], z: KGal.PLAYER_Z, diam: S.diam });
  for (const e of GAL.events.splice(0)) {
    if (e.t === 'dive') KSnd.se('galaga_19'); else if (e.t === 'shot') KSnd.se('galaga_04'); else if (e.t === 'hit') KSnd.se('galaga_23'); else if (e.t === 'beam') KSnd.se('galaga_05'); else if (e.t === 'beamBack') KSnd.se('galaga_09'); else if (e.t === 'rescue') KSnd.se('galaga_17');   // ids 0x3d, 0x41, 0x49   // ids 0x4b, 0x3c, 0x4f
    else if (e.t === 'stage' && (e.stage === 2 || e.stage === 3)) { const n = e.stage; kingTalk(6 + n - 1, () => { KSnd.se(n === 2 ? 'galaga_13' : 'galaga_20'); EX.banner = { n, f: S.frame }; }); }   // ids 0x45, 0x4c
    else if (e.t === 'clear' && !EX.done) { EX.done = true; S.won = true; KSnd.stopBgm(); KSnd.se('KD_SE_game_20'); }
  }
}
function tekSeq() {   // FUN_00032880: state 2 waits for kuma_down (id 46) and 31 frames (1 when there is no trick), state 3 plays one 15 frame pulse per step (a 60 frame one for the fourth) with the sounds of ids 47 to 52, then the run ends
  const q = EX.seq, tc = EX.techs.length, b = EX.bonus || 0;
  if (q.st === 2) {
    if (++q.c < 29 || q.c < q.dur) return;   // kuma_down is 0.94 s = 29 frames
    const n = Math.max(tc, 1) + (b > 0 ? b - 1 : 0); q.pd = n === 1 ? 1 : n + 1; q.st = 3; q.i = 0; q.p = 15;
    KSnd.se(EX.tech ? 'kuma_waza01' : 'kuma_dm_l_02'); return;
  }
  if (q.st !== 3 || --q.p > 0) return;
  q.p = 15; const i0 = q.i++;
  if (q.i >= q.pd) { q.st = 4; S.won = true; KSnd.stopBgm(); KSnd.se('KD_SE_game_20'); return; }
  const at = b === 2 ? 'kuma_at_m_02' : null;
  const snd = i0 === 0 ? 'kuma_waza02' : i0 === 1 ? (tc === 2 ? at : 'kuma_waza03') : i0 === 2 ? (b === 3 ? 'kuma_at_m_03' : at) : null;
  if (snd) KSnd.se(snd);
  if (i0 === 3) q.p = 60;
}
function exTick() {
  if (EXG === 2 && !EX.hit) { const R = S.diam / 2; for (const o of S.objs) if (o.n === 'HEIHACHI' && o.state === 'map' && Math.hypot(o.pos[0] - S.pos[0], o.pos[1] - S.pos[1], o.pos[2] - S.pos[2]) <= R + o.maxlen) { EX.hit = true; EX.freezeF = S.frame; EX.tech = tekScore(); EX.score = EX.tech + tekTimeBonus(); if (!o.noStatueRoll && (EX.techs.length || S.diam * 10 >= o.catchMm)) { const sv = [o.pos[0] - S.pos[0], o.pos[1] - S.pos[1], o.pos[2] - S.pos[2]]; KSim.attachMono(S, o, sv); } /* only with at least one trick, or with a ball over the statue's own catch size (445.7 cm): MonoHit.cppi sets sw_size ON when techCount is not 0; without a trick the run just ends (A223). The statue is rolled up when it triggers the run's end: it counts and adds its size (testers 2026-12-10, A180) */ EX.seq = { c: 0, st: 2, dur: EX.techs.length ? 31 : 1, i: 0, p: 15, pd: 0 }; KSnd.se('kuma_down'); break; } }   // touching the statue (mono name index 0x1a, MonoHit) sets clearFlag 1 and plays id 46; the run is over when the trick popup (FUN_00032880) reaches clearFlag 4 (A161)
  if (EXG === 2 && EX.seq) tekSeq();
  if (EXG === 3 && GAL) EX.score = galScore();
  if (EXG === 1 && PAC) { pacPost(); if (EX.dots && pacRemain() === 0) { S.won = true; KSnd.stopBgm(); KSnd.se('KD_SE_game_20'); } }   // Game::sCheck1P: no pac-dot or pellet left on the map is a success (GameClear.cppi)
}

// ---- exact size mode ----
// Roll to the target size, then "Stop with this size" in the pause menu (the King's own line asks for it). Target and tolerance come from the stage's MISSION_DATA_EXT (A91).
const perfMm = () => Math.max(10, Math.floor((play.mis.exact_mm || 0) * 0.01 + 1e-9));   // A195: the Perfect option counts a miss of 1 percent of the goal or less (1 cm at least), Nonny 2026-12-09
function exactRaw() { return Math.abs(Math.floor(S.diam * 10 + 1e-6) - play.mis.exact_mm); }   // the real miss in whole mm
function exactErr() { const e = exactRaw(); return OPT.perfect && e <= perfMm() ? 0 : e; }   // whole mm away from the target; with the Perfect option a miss of 1 cm or less counts as exact for the King's line and the label

// ---- gamepad (A200, pad.js): Start pauses, B resumes, the pause menu and the result card work with the D-pad and A ----
if (window.KPad) {
  KPad.on('start', () => { if (kin && !paused) { kinSkipIt(); return; } if (resShown && dlgRes && $('rRetry').style.display !== 'block') { dlgRes.next(); return; } if (G.ready && !(S && (S.won || lost))) setPause(!paused); });
  KPad.on('x', () => { if (G.ready && !paused && !kin && $('bStop').style.display === 'block') $('bStop').click(); });
  KPad.on('menuback', () => { if (paused) PM.leave(); });
  KPad.navRoot(() => kin && !paused ? $('kin') : paused ? $('pause') : ($('res') && $('res').style.display !== 'none' && $('res').style.display ? $('res') : null));
}
