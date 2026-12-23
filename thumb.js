// Small model pictures for the Collection (A206): draws one object model of a stage into a canvas, turned a little and tilted, lit like the viewer. Needs data/<stage>/obj.json, obj.bin and tex/.
(function (root) {
  'use strict';
  const M = {
    persp(f, a, n, fa) { const t = 1 / Math.tan(f / 2), nf = 1 / (n - fa); return [-t / a, 0, 0, 0, 0, t, 0, 0, 0, 0, (fa + n) * nf, -1, 0, 0, 2 * fa * n * nf, 0]; },   // x negated like the viewer (the visual data is left handed)
    mul(a, b) { const o = new Array(16); for (let c = 0; c < 4; c++) for (let r = 0; r < 4; r++) { let s = 0; for (let k = 0; k < 4; k++) s += a[k * 4 + r] * b[c * 4 + k]; o[c * 4 + r] = s; } return o; },
    look(e, t, u) {
      let z = [e[0] - t[0], e[1] - t[1], e[2] - t[2]], l = Math.hypot(...z); z = z.map(v => v / l);
      let x = [u[1] * z[2] - u[2] * z[1], u[2] * z[0] - u[0] * z[2], u[0] * z[1] - u[1] * z[0]]; l = Math.hypot(...x); x = x.map(v => v / l);
      const y = [z[1] * x[2] - z[2] * x[1], z[2] * x[0] - z[0] * x[2], z[0] * x[1] - z[1] * x[0]];
      return [x[0], y[0], z[0], 0, x[1], y[1], z[1], 0, x[2], y[2], z[2], 0, -(x[0] * e[0] + x[1] * e[1] + x[2] * e[2]), -(y[0] * e[0] + y[1] * e[1] + y[2] * e[2]), -(z[0] * e[0] + z[1] * e[1] + z[2] * e[2]), 1];
    },
  };
  const VS = 'attribute vec3 aPos; attribute vec3 aNrm; attribute vec2 aUv; uniform mat4 uVP; varying vec3 vN; varying vec2 vUv; void main() { gl_Position = uVP * vec4(aPos, 1.0); vN = aNrm; vUv = aUv; }';
  const FS = 'precision mediump float; varying vec3 vN; varying vec2 vUv; uniform sampler2D uTex; uniform float uUseTex; void main() { vec4 c = uUseTex > 0.5 ? texture2D(uTex, vUv) : vec4(0.8, 0.8, 0.8, 1.0); if (c.a < 0.4) discard; vec3 n = normalize(vN); float l = 0.55 + 0.45 * abs(dot(n, normalize(vec3(0.4, 0.8, 0.5)))); gl_FragColor = vec4(c.rgb * l, 1.0); }';
  let gl = null, canvas = null, P = null, L = null; const groups = {};
  function init(cv) {
    if (gl && canvas === cv) return true;
    canvas = cv; gl = cv.getContext('webgl', { alpha: true, premultipliedAlpha: false, antialias: true, preserveDrawingBuffer: true }); if (!gl) return false;
    const mk = (ty, src) => { const s = gl.createShader(ty); gl.shaderSource(s, src); gl.compileShader(s); return s; };
    P = gl.createProgram(); gl.attachShader(P, mk(gl.VERTEX_SHADER, VS)); gl.attachShader(P, mk(gl.FRAGMENT_SHADER, FS)); gl.linkProgram(P);
    L = { pos: gl.getAttribLocation(P, 'aPos'), nrm: gl.getAttribLocation(P, 'aNrm'), uv: gl.getAttribLocation(P, 'aUv'), vp: gl.getUniformLocation(P, 'uVP'), tex: gl.getUniformLocation(P, 'uTex'), use: gl.getUniformLocation(P, 'uUseTex') };
    return true;
  }
  const pow2 = n => (n & (n - 1)) === 0;
  function group(stage) {
    if (groups[stage]) return groups[stage];
    return groups[stage] = (async () => {
      const base = 'data/' + stage + '/', man = await KData.json(base + 'obj.json?v=13'), buf = await KData.buf(base + 'obj.bin?v=13');
      const vbo = gl.createBuffer(); gl.bindBuffer(gl.ARRAY_BUFFER, vbo); gl.bufferData(gl.ARRAY_BUFFER, buf, gl.STATIC_DRAW);
      const ibo = gl.createBuffer(); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, ibo); gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, buf, gl.STATIC_DRAW);
      const texs = {};
      await Promise.all(man.tex.map(async n => {
        try {
          const img = await KData.img(base + 'tex/' + n + '.png'), t = gl.createTexture(); gl.bindTexture(gl.TEXTURE_2D, t); gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, img);
          const ok = pow2(img.width) && pow2(img.height); if (ok) gl.generateMipmap(gl.TEXTURE_2D);
          gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, ok ? gl.LINEAR_MIPMAP_LINEAR : gl.LINEAR); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
          const w = ok ? gl.REPEAT : gl.CLAMP_TO_EDGE; gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, w); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, w); texs[n] = t;
        } catch (e) {}
      }));
      const f32 = new Float32Array(buf), byName = {};
      for (const m of man.models) { let lo = [1e9, 1e9, 1e9], hi = [-1e9, -1e9, -1e9]; for (let i = 0; i < m.nv; i++) for (let k = 0; k < 3; k++) { const v = f32[m.voff / 4 + i * 8 + k]; if (v < lo[k]) lo[k] = v; if (v > hi[k]) hi[k] = v; } m.lo = lo; m.hi = hi; byName[m.name] = m; }
      return { vbo, ibo, texs, byName };
    })().catch(e => { delete groups[stage]; throw e; });   // a failed download is tried again the next time
  }
  // draw one model, yaw in radians. Returns false when the model is not in the stage's object file
  async function draw(stage, modelName, yaw) {
    if (!gl) return false; const g = await group(stage), m = g.byName[modelName];
    const w = canvas.width, h = canvas.height; gl.viewport(0, 0, w, h); gl.clearColor(0, 0, 0, 0); gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
    if (!m) return false;
    const c = [0, 1, 2].map(k => (m.lo[k] + m.hi[k]) / 2), ext = Math.hypot(m.hi[0] - m.lo[0], m.hi[1] - m.lo[1], m.hi[2] - m.lo[2]) || 1, d = ext * 1.9, pit = 0.42, yw = yaw === undefined ? 0.6 : yaw;
    const eye = [c[0] + d * Math.cos(pit) * Math.sin(yw), c[1] + d * Math.sin(pit), c[2] + d * Math.cos(pit) * Math.cos(yw)];
    const vp = M.mul(M.persp(0.6, w / h, d / 100, d * 10), M.look(eye, c, [0, 1, 0]));
    gl.enable(gl.DEPTH_TEST); gl.useProgram(P); gl.uniformMatrix4fv(L.vp, false, vp); gl.uniform1i(L.tex, 0);
    gl.bindBuffer(gl.ARRAY_BUFFER, g.vbo); gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, g.ibo);
    gl.enableVertexAttribArray(L.pos); gl.enableVertexAttribArray(L.nrm); gl.enableVertexAttribArray(L.uv);
    gl.vertexAttribPointer(L.pos, 3, gl.FLOAT, false, 32, m.voff); gl.vertexAttribPointer(L.nrm, 3, gl.FLOAT, false, 32, m.voff + 12); gl.vertexAttribPointer(L.uv, 2, gl.FLOAT, false, 32, m.voff + 24);
    for (const s of m.subs) { const t = g.texs[s.tex]; gl.uniform1f(L.use, t ? 1 : 0); if (t) { gl.activeTexture(gl.TEXTURE0); gl.bindTexture(gl.TEXTURE_2D, t); } gl.drawElements(gl.TRIANGLES, s.n, gl.UNSIGNED_SHORT, s.off); }
    return true;
  }
  root.KThumb = { init, draw };
})(typeof window !== 'undefined' ? window : globalThis);
