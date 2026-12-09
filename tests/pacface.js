// Pac-Man ghost facing check (P11, A175): does the model's front (+z, as Pac-Man's own yaw uses it) point along the ghost's world motion with rot = eulerView(0, angle)?
const fs = require('fs'), K = require('../sim.js'), KP = require('../pacman.js');
const maze = JSON.parse(fs.readFileSync(__dirname + '/../data/S007/maze.json', 'utf8')), P = KP.create(maze, 7);
const eulY = a => K.eulerView(0, a * 180 / Math.PI, 0);
const stats = {}; let n = 0, ok = 0;
for (let f = 0; f < 3000; f++) {
  const prev = P.ghosts.map(g => KP.pose(P, g)); P.ghosts.forEach(g => KP.stepGhost(P, g));
  P.ghosts.forEach((g, i) => {
    if (g.st !== 0) return; const q = KP.pose(P, g), p = prev[i], vx = q.x - p.x, vz = -(q.z - p.z); if (Math.hypot(vx, vz) < 1e-4 || Math.hypot(vx, vz) > 5) return;
    const R = eulY(q.face), fw = [R[2], R[8]], d = (fw[0] * vx + fw[1] * vz) / Math.hypot(vx, vz), key = (Math.abs(vx) > Math.abs(vz) ? 'x' : 'z') + (g.dir ? '1' : '0') + (Math.abs(vx) > Math.abs(vz) ? (vx > 0 ? '+' : '-') : (vz > 0 ? '+' : '-'));
    stats[key] = stats[key] || [0, 0]; stats[key][0]++; stats[key][1] += d; n++; if (d > 0.9) ok++;
  });
}
console.log(JSON.stringify(Object.fromEntries(Object.entries(stats).map(([k, v]) => [k, (v[1] / v[0]).toFixed(2) + ' x' + v[0]]))), 'aligned', ok, 'of', n);
process.exit(ok === n ? 0 : (stats && n && ok / n > 0.99 ? 0 : 1));
