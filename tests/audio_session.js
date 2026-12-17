// iOS silent switch: start() sets navigator.audioSession.type to 'playback' before the context is made; browsers without audioSession, or one that throws, still start (A185)
const path = require('path');
function run(nav) {
  class AC { constructor() { this.state = 'running'; this.currentTime = 0; this.destination = {}; AC.made++; } createGain() { return { connect() { }, gain: { value: 1 } }; } resume() { return Promise.resolve(); } createBuffer() { return {}; } createBufferSource() { return { connect() { }, start() { } }; } }
  AC.made = 0;
  const root = { AudioContext: AC, addEventListener() { }, document: null, navigator: nav };
  global.fetch = () => Promise.resolve({ ok: true, arrayBuffer: () => Promise.resolve(new ArrayBuffer(8)) });
  global.localStorage = { getItem: () => null, setItem() { } };
  delete require.cache[require.resolve(path.join(__dirname, '..', 'audio.js'))];
  global.window = root; require(path.join(__dirname, '..', 'audio.js'));
  root.KSnd.start(); return AC.made;
}
let ok = true; const chk = (c, m) => { console.log(c ? 'ok  ' : 'FAIL', m); if (!c) ok = false; };
{ const nav = { audioSession: { type: 'auto' } }; const made = run(nav); chk(made === 1 && nav.audioSession.type === 'playback', 'audioSession set to playback, context made'); }
chk(run({}) === 1, 'no audioSession: context still made');
chk(run(undefined) === 1, 'no navigator: context still made');
{ const nav = { audioSession: { set type(v) { throw new Error('x'); } } }; chk(run(nav) === 1, 'throwing audioSession: context still made'); }
process.exit(ok ? 0 : 1);
