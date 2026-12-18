// A186: the tractor beam must not be a wall: a ball rolling sideways into a running beam with things on it is captured (within 10 cm of the beam x), not stopped outside that. Run: QS="?stage=S021&mode=extra" SCRIPT=tests/gal_beamwall.js node tests/game_smoke.js
const assert = require('assert');
module.exports = async ({ g, ctx, step, K }) => {
  const S = g.S, ex = () => g.ex(), O = S.objs; const keys = require('vm').runInContext('keys', ctx);
  step(3); step(30 * 60);
  const GA = ex().GAL, KG = ctx.window.KGal;
  const take = GA.slots.filter(q => q.st === 3 && q.row[6] !== 0 && !O[q.mono].noPick && O[q.mono].state === 'map').slice(0, 5);
  for (const q of take) { const oo = O[q.mono]; S.pos[0] = oo.pos[0]; S.pos[2] = oo.pos[2]; S.pos[1] = S.diam / 2 + 2; S.v = [0, 0]; step(2); }
  const n0 = S.attached.filter(o => o.state === 'ball').length; assert(n0 >= 3, 'picked enough ' + n0);
  const boss = GA.slots.find(q => q.row[6] === 0 && q.beam === 0 && q.st === 3 && O[q.mono].state === 'map'); assert(boss, 'boss in formation');
  for (const side of [1, -1]) {
    S.pos[0] = 0; S.pos[2] = -60; S.pos[1] = S.diam / 2 + 2; S.v = [0, 0]; GA.timers.forEach(t => { t.on = false; });
    boss.lives = 3; KG.startDive(GA, boss, 3); let f = 0; for (; f < 400 && !GA.beams[0].on; f++) step(1); assert(GA.beams[0].on, 'beam on');
    const bx = GA.beams[0].x; S.pos[0] = Math.max(-60, Math.min(60, bx + side * 45)); S.v = [0, 0];
    // roll toward the beam: Right moves to -x on screen terms in the rolled camera, so try both keys and keep the one that closes the distance
    let best = 1e9, capAt = -1; const key = (side > 0) ? 'ArrowRight' : 'ArrowLeft';
    for (const kk of [key, key === 'ArrowRight' ? 'ArrowLeft' : 'ArrowRight']) {
      S.pos[0] = Math.max(-60, Math.min(60, bx + side * 45)); S.v = [0, 0]; for (const k of ['ArrowLeft', 'ArrowRight']) keys[k] = false; keys[kk] = true;
      let f2 = 0, minD = 1e9; for (; f2 < 200 && GA.beams[0].on && !GA.beams[0].cap; f2++) { step(1); minD = Math.min(minD, Math.abs(S.pos[0] - bx)); if (process.env.TR && f2 % 10 === 0) console.log('  f', f2, 'x', S.pos[0].toFixed(1), 'v', S.v[0].toFixed(2), 'beam', GA.beams[0].x.toFixed(1)); }
      keys[kk] = false; console.log('side', side, 'key', kk, 'beam x', bx.toFixed(1), 'closest', minD.toFixed(1), 'captured', GA.beams[0].cap, 'frames', f2);
      best = Math.min(best, minD); if (GA.beams[0].cap) { capAt = f2; break; }
      if (!GA.beams[0].on) break;
    }
    if (side === 1) assert(capAt >= 0, 'side ' + side + ': rolled into the beam and was not captured, closest ' + best.toFixed(1));
    else { assert(GA.beams[0].list.length > 0 && capAt < 0, 'R2-29: second pass, the beam already holds things, so it must not take more (cap ' + capAt + ')'); assert(best > 8 && Math.abs(S.pos[0] - bx) > 9, 'R2-29: the used beam pushes the ball out, closest ' + best.toFixed(1) + ', now ' + Math.abs(S.pos[0] - bx).toFixed(1)); console.log('used beam repelled: closest', best.toFixed(1), 'now', Math.abs(S.pos[0] - bx).toFixed(1)); }
    for (f = 0; f < 600 && GA.beams[0].on; f++) step(1);
    // pick enough again for the next pass
    for (const q of take) { const oo = O[q.mono]; if (oo.state === 'map') { S.pos[0] = oo.pos[0]; S.pos[2] = oo.pos[2]; S.pos[1] = S.diam / 2 + 2; S.v = [0, 0]; step(2); } }
    S.pos[2] = -60; step(1);
  }
  console.log('PASS beam');
};
