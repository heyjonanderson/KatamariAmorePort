// Stage jingles must not stack: restarts before the first tap queue one copy, and a new jingle replaces the one still playing (A183)
const path = require('path');
function make() {
  const stats = { started: 0, active: 0, maxActive: 0 };
  const node = () => ({ connect() { }, gain: { value: 1, setValueAtTime() { }, linearRampToValueAtTime() { }, cancelScheduledValues() { } } });
  class AC { constructor() { this.state = 'running'; this.currentTime = 0; this.destination = {}; } createGain() { return node(); } resume() { return Promise.resolve(); } createBuffer() { return { duration: 1 }; } decodeAudioData(a, ok) { ok({ duration: 5 }); }
    createBufferSource() { const s = { buffer: null, connect() { }, loop: false, on: false, start() { this.on = true; stats.started++; stats.active++; stats.maxActive = Math.max(stats.maxActive, stats.active); }, stop() { if (this.on) { this.on = false; stats.active--; } if (this.onended) this.onended(); } }; return s; } }
  const root = { AudioContext: AC, addEventListener() { }, document: null };
  global.fetch = () => Promise.resolve({ ok: true, arrayBuffer: () => Promise.resolve(new ArrayBuffer(8)) });
  global.localStorage = { getItem: () => null, setItem() { } };
  delete require.cache[require.resolve(path.join(__dirname, '..', 'audio.js'))];
  global.window = root; require(path.join(__dirname, '..', 'audio.js'));
  return { K: root.KSnd, stats };
}
const wait = ms => new Promise(r => setTimeout(r, ms));
(async () => {
  let ok = true; const chk = (c, m) => { console.log(c ? 'ok  ' : 'FAIL', m); if (!c) ok = false; };
  { const { K, stats } = make(); for (let i = 0; i < 4; i++) K.se('galaga_11'); await wait(20); K.start(); await wait(40); chk(stats.started === 1, 'four restarts before the first tap play one jingle, started ' + stats.started); }
  { const { K, stats } = make(); K.start(); await wait(10); for (let i = 0; i < 4; i++) { K.se('galaga_11'); await wait(90); } chk(stats.started === 4 && stats.maxActive === 1, 'a new copy replaces the playing one, started ' + stats.started + ' max at once ' + stats.maxActive); K.se('galaga_13'); await wait(90); chk(stats.maxActive === 1 && stats.active === 1, 'a different jingle also replaces it'); K.stopJingles(); chk(stats.active === 0, 'stopJingles silences them'); K.se('galaga_04'); await wait(90); K.se('galaga_04'); await wait(90); chk(stats.active === 2, 'ordinary effects still overlap'); }
  process.exit(ok ? 0 : 1);
})();
