// KImp_play: writes data/<stage>/play.json (mission tables, object info, placements, ground and hit polygons). Ported from tools/export_play.py in five pieces by the local model (tasks 021 to 025), assembled and checked by llm/native/mkplay.py and vimp.js 960.
'use strict';
(function () {
const P_A = (() => {
  // ---- helpers (prefix A_) ----
  function A_dv(b, o, len) { return new DataView(b.buffer, b.byteOffset + o, len); }
  function A_u16(b, o) { return A_dv(b, o, 2).getUint16(0); }
  function A_u32(b, o) { return A_dv(b, o, 4).getUint32(0); }
  function A_i32(b, o) { return A_dv(b, o, 4).getInt32(0); }
  function A_f32(b, o) { return A_dv(b, o, 4).getFloat32(0); }
  function A_latin1(b) { let s = ''; for (let i = 0; i < b.length; i++) s += String.fromCharCode(b[i]); return s; }
  function A_rstrip(s) { return s.replace(/\s+$/, ''); }
  function A_strip(s) { return s.replace(/^\s+/, '').replace(/\s+$/, ''); }
  function A_has(o, k) { return Object.prototype.hasOwnProperty.call(o, k); }
  function A_pyRound(x, n) { const m = Math.pow(10, n), y = x * m; let r = Math.round(y); if (Math.abs(y - Math.trunc(y)) === 0.5) r = 2 * Math.round(y / 2); return r / m; }
  function pyRound(x, n) { return A_pyRound(x, n); }

  // ---- mis_sections ----
  function misSections(c) {
    const n = A_u16(c, 0);
    const ent = [];
    for (let i = 0; i < n; i++) {
      const o = 2 + i * 21;
      const nm = A_rstrip(A_latin1(c.subarray(o, o + 16)));
      const ty = c[o + 16];
      const off = A_u32(c, o + 17);
      ent.push([nm, ty, off]);
    }
    const ends = [];
    for (let i = 1; i < ent.length; i++) ends.push(ent[i][2]);
    ends.push(c.length);
    const out = {};
    for (let i = 0; i < ent.length; i++) {
      out[ent[i][0]] = { ty: ent[i][1], body: c.subarray(ent[i][2], ends[i]) };
    }
    return out;
  }

  // ---- floats ----
  function floatsOf(b) {
    const k = A_u16(b, 0);
    const out = [];
    for (let i = 0; i < k; i++) out.push(A_f32(b, 2 + 4 * i));
    return out;
  }

  // ---- extra_mis ----
  function extraMis(sec) {
    const t1 = A_has(sec, 'TIME_LIMIT_1') ? sec.TIME_LIMIT_1 : null;
    const tb = (t1 && t1.body && t1.body.length > 0) ? t1.body : sec.TIME_LIMIT.body;
    const n = A_u16(tb, 0);
    const tln = [];
    for (let i = 0; i < n; i++) tln.push(A_u32(tb, 2 + 4 * i));
    const me = sec.MISSION_DATA_EXT.body;
    const a = A_i32(me, 2);
    const b = A_i32(me, 6);
    const c1 = A_i32(me, 30);
    return { time_limit_n: tln, exact_mm: a, exact_tol_mm: b, ta_goal_mm: c1 };
  }

  // ---- build mis ----
  function buildMis(sec) {
    const sp = floatsOf(sec.SPEED_TABLE.body);
    const nrec = Math.max(0, Math.floor((sp.length - 2) / 21));
    const recs = [];
    for (let k = 0; k < nrec; k++) recs.push(sp.slice(2 + 21 * k, 23 + 21 * k));

    const md = sec.MISSION_DATA.body;
    const mf = [];
    for (let k = 0; k < 11; k++) mf.push(A_f32(md, 7 + 4 * k));

    const cf = floatsOf(sec.CAMERA_DATA.body);
    const cam = [];
    for (let i = 0; i + 10 <= cf.length; i += 10) { if (cf[i] >= 0) cam.push(cf.slice(i, i + 10)); }

    const hasG = A_has(sec, 'GRAPHICS');
    const gb = hasG ? sec.GRAPHICS.body : null;
    const gr = hasG
      ? [A_f32(gb, 2), A_f32(gb, 6), A_f32(gb, 10), A_f32(gb, 14)]
      : [0.01, 10000.0, 0.01, 10000.0];

    const tb = sec.TIME_LIMIT.body;
    const ntl = A_u16(tb, 0);
    const tl = [];
    for (let i = 0; i < ntl; i++) tl.push(A_u32(tb, 2 + 4 * i));

    const es = A_has(sec, 'ERASE_STOPPER') ? sec.ERASE_STOPPER.body : new Uint8Array([0, 0]);
    const en = A_u16(es, 0);
    const ev = [];
    for (let i = 0; i < en; i++) ev.push(A_i32(es, 2 + 4 * i));
    const stoppers = [];
    for (let k = 0; k + 1 < ev.length; k += 2) {
      if (ev[k] < 0) break;
      stoppers.push([ev[k], ev[k + 1]]);
    }

    const rpb = sec.RECOVERY_POINT.body;
    const rp = [A_f32(rpb, 2), A_f32(rpb, 6), A_f32(rpb, 10), A_f32(rpb, 14), A_f32(rpb, 18)];

    const ex = sec.MISSION_DATA_EXT.body;
    const target = A_strip(A_latin1(ex.subarray(10, 26)));

    const speed = [];
    for (let i = 0; i < recs.length; i++) { const r = recs[i]; if (r.length === 21 && r[0] >= 0) speed.push(r.slice()); }

    let clear = null;
    if (hasG) {
      const cb = gb.subarray(18, 21);
      clear = [];
      for (let i = 0; i < cb.length; i++) clear.push(cb[i] / 255);
    }

    const mis = {
      target: target,
      target_raw: target,
      stoppers: stoppers,
      addvol: floatsOf(sec.VOLUME_RATIO.body),
      gravity: floatsOf(sec.GRAVITY.body),
      speed: speed,
      speed_limit: sp[0],
      speed_k: sp[1],
      mission_floats: mf,
      recover: rp,
      time_limit: tl,
      camera: cam,
      near: gr[0],
      far: gr[1],
      near2: gr[2],
      far2: gr[3],
      clear: clear,
      ouji_scale: floatsOf(sec.OUJI_SCALE.body)[0],
      ouji_jump: floatsOf(sec.OUJI_JUMP.body)
    };
    const em = extraMis(sec);
    for (const k in em) mis[k] = em[k];
    return mis;
  }
return { misSections, buildMis };
})();
const P_C = (() => {
  function C_latin1(b) { let s = ''; for (let i = 0; i < b.length; i++) s += String.fromCharCode(b[i]); return s; }
  function C_dv(b) { return new DataView(b.buffer, b.byteOffset, b.byteLength); }
  function C_rstrip(s) { return s.replace(/\s+$/, ''); }
  function C_strip(s) { return s.replace(/^\s+/, '').replace(/\s+$/, ''); }
  function C_pyRound(x, n) { const m = Math.pow(10, n), y = x * m; let r = Math.round(y); if (Math.abs(y - Math.trunc(y)) === 0.5) r = 2 * Math.round(y / 2); return r / m; }
  function C_floats(b) { const dv = C_dv(b); const k = dv.getUint16(0); const out = []; for (let i = 0; i < k; i++) out.push(dv.getFloat32(2 + 4 * i)); return out; }
  function C_misSections(c) {
      const dv = C_dv(c);
      const n = dv.getUint16(0);
      const ent = [];
      for (let i = 0; i < n; i++) {
          const o = 2 + i * 21;
          ent.push([C_rstrip(C_latin1(c.subarray(o, o + 16))), c[o + 16], dv.getUint32(o + 17)]);
      }
      const ends = [];
      for (let i = 1; i < ent.length; i++) ends.push(ent[i][2]);
      ends.push(c.length);
      const out = {};
      for (let i = 0; i < ent.length; i++) out[ent[i][0]] = [ent[i][1], c.subarray(ent[i][2], ends[i])];
      return out;
  }
  function C_chunk(chunks, name) {
      for (let i = 0; i < chunks.length; i++) if (chunks[i].name === name) return chunks[i].payload;
      return null;
  }

  function buildInfo(mons, namesEn, mlstChunks, have) {
      const info = {};
      for (let mi = 0; mi < mons.length; mi++) {
          let m = mons[mi];
          let real = m.model, path_info = null, cse = null, anim = null;
          if (/^MI[a-z]/.test(real)) {                       // mission item wrapper chunk (ANIME / PATH / CATCH_SE) that names the real model, e.g. MIaWDECK -> Msa0000
              const mc = C_chunk(mlstChunks, real);
              let mm = null;
              if (mc) { const r = /M[a-z]{2}\d{4}/.exec(C_latin1(mc)); if (r) mm = r[0]; }
              if (mm) real = mm;
              if (mc) {
                  const ms = C_misSections(mc);
                  if ('PATH' in ms && ms['PATH'][1].length >= 12) {
                      const pbody = ms['PATH'][1], pdv = C_dv(pbody);
                      path_info = { no: pdv.getUint16(2), speed: pdv.getFloat32(pbody.length - 4) };
                  }
                  if ('ANIME' in ms) {                          // [u16 version, u16 n, n x 16-byte model names, f32 speed]: a flip-book. Frames are shown in order, advancing `speed` frames per tick (A59)
                      const ab = ms['ANIME'][1], ad = C_dv(ab);
                      const an = ad.getUint16(2);
                      if (an > 1 && ab.length >= 4 + 16 * an + 4) {
                          const fr = [];
                          for (let q = 0; q < an; q++) fr.push(C_strip(C_latin1(ab.subarray(4 + 16 * q, 20 + 16 * q))));
                          anim = { frames: fr, speed: C_pyRound(ad.getFloat32(4 + 16 * an), 5) };
                      }
                  }
                  if ('CATCH_SE' in ms) {
                      const cb = ms['CATCH_SE'][1], cd = C_dv(cb), cnt = Math.floor(cb.length / 2), arr = [];
                      for (let i = 0; i < cnt; i++) arr.push(cd.getUint16(2 * i));
                      cse = arr;
                  }
              }
          }
          if (!(real in have)) continue;
          m = Object.assign({}, m, { model_real: real, special: /^MI[a-z]/.test(m.model) });
          const P = have[real].pos;
          const lo = [], hi = [];
          for (let k = 0; k < 3; k++) {
              let mn = Infinity, mx = -Infinity;
              for (let i = 0; i < P.length; i++) { const v = P[i][k]; if (v < mn) mn = v; if (v > mx) mx = v; }
              lo.push(mn); hi.push(mx);
          }
          let w, h, dd;
          const bb_ = have[real].bbox;                          // stored model box (flag 0x10): the engine's getMaxMin returns this when present (A78)
          if (bb_) { w = Math.max(Math.abs(bb_[3] - bb_[0]), 0.1) * 0.01; h = Math.max(Math.abs(bb_[4] - bb_[1]), 0.1) * 0.01; dd = Math.max(Math.abs(bb_[5] - bb_[2]), 0.1) * 0.01; }
          else { w = Math.max(hi[0] - lo[0], 0.1) * 0.01; h = Math.max(hi[1] - lo[1], 0.1) * 0.01; dd = Math.max(hi[2] - lo[2], 0.1) * 0.01; }
          info[m.name] = {
              path: path_info, catch_se: cse, anim: anim, cat: m.cat,
              label: mi < namesEn.length ? namesEn[mi] : m.name,
              model: real, special: m.special, lo: lo, hi: hi, boxvol: w * h * dd,
              catch_mm: m.f[0], vol_ratio: m.f[1], add_ratio: m.f[2]
          };
      }
      return info;
  }
return { buildInfo, sections: C_misSections, floats: C_floats };
})();
const P_B = (() => {
  function pyRound(x, n) { const m = Math.pow(10, n), y = x * m; let r = Math.round(y); if (Math.abs(y - Math.trunc(y)) === 0.5) r = 2 * Math.round(y / 2); return r / m; }

  // latin1 decode of a Uint8Array (Python bytes.decode('latin1'))
  function B_latin1(u8) { let s = ''; for (let i = 0; i < u8.length; i++) s += String.fromCharCode(u8[i]); return s; }

  // Python str.strip() with no argument: whitespace only, NUL is NOT whitespace
  function B_strip(s) { return s.replace(/^\s+/, '').replace(/\s+$/, ''); }

  // Python str.strip('\x00 ')
  function B_strip_nul(s) { return s.replace(/^[\x00\s]+/, '').replace(/[\x00\s]+$/, ''); }

  function buildPlacements(mlocChunks, info, parseMloc) {
    const mis = {};
    const objs = [];
    const by_mode = {};
    let layers = [];

    const chunksNamed = (nm) => mlocChunks.filter((c) => c.name === nm);

    // ---- MP_INF : placement layer sets per mode ----
    const infList = chunksNamed('MP_INF');
    if (infList.length) {
      const ib = infList[0].payload;
      const dv = new DataView(ib.buffer, ib.byteOffset, ib.byteLength);
      const nsec = dv.getUint16(0);
      for (let q = 0; q < nsec; q++) {
        const o_ = 2 + 21 * q;
        if (o_ + 21 > ib.length) break;
        const sn = B_strip(B_latin1(ib.subarray(o_, o_ + 16)));
        const so = dv.getUint32(o_ + 17);
        let kk = so + 2;
        let recs_ = [];
        while (kk + 20 <= ib.length) {
          const f_ = dv.getFloat32(kk);
          recs_.push([f_, B_strip_nul(B_latin1(ib.subarray(kk + 4, kk + 20)))]);
          kk += 20;
          if (f_ < 0) break;
        }
        recs_ = recs_.filter((r) => r[0] >= 0 && r[1].startsWith('MP_'));
        // layer i opens when the ball reaches the size of record i+1
        by_mode[sn] = recs_.map((r, n_) => ({ set: r[1], until: (n_ + 1 < recs_.length ? recs_[n_ + 1][0] : -1.0) }));
      }
    }

    layers = by_mode['PL_STORY'];
    mis['layers_by_mode'] = {
      S: by_mode['PL_STORY'],
      T: (by_mode['PL_TIME_ATTACK'] !== undefined ? by_mode['PL_TIME_ATTACK'] : layers),
      J: (by_mode['PL_JUST_SIZE'] !== undefined ? by_mode['PL_JUST_SIZE'] : layers),
      E: (by_mode['PL_ETERNAL'] !== undefined ? by_mode['PL_ETERNAL'] : layers)
    };
    if ('PL_FREE' in by_mode) mis['layers_by_mode']['F'] = by_mode['PL_FREE'];
    mis['layers'] = layers;

    // ---- SPLINE : camera / path splines ----
    const spList = chunksNamed('SPLINE');
    const splines = {};
    mis['splines'] = splines;
    if (spList.length) {
      const sb = spList[0].payload;
      const sm = P_C.sections(sb);
      for (const nm in sm) {
        const m = /^SPLINE_PATH(\d+)$/.exec(nm);
        if (!m) continue;
        const fl = P_C.floats(sm[nm][1]);
        const pts = [];
        for (let k = 0; k + 2 < fl.length; k += 3) {
          pts.push([pyRound(fl[k], 3), pyRound(fl[k + 1], 3), pyRound(-fl[k + 2], 3)]);
        }
        splines[parseInt(m[1], 10)] = pts;
      }
    }

    // ---- placement sets (type 4 chunks named MP_Xnn) ----
    for (const c of mlocChunks) {
      if (c.type === 4 && /^MP_[A-Z]\d\d$/.test(c.name)) {
        const res = parseMloc(c.payload);
        const recs2 = res[1];
        for (const q of recs2) {
          if (Object.prototype.hasOwnProperty.call(info, q.name)) {
            objs.push({
              n: q.name,
              set: c.name[3],
              layer: parseInt(c.name.slice(-2), 10),
              p: [pyRound(q.pos[0], 3), pyRound(q.pos[1], 3), pyRound(-q.pos[2], 3)],
              r: q.rot.map((x) => pyRound(x, 3))
            });
          }
        }
      }
    }

    // HIT_MAP collision polygons, triangulated, z mirrored to view space (next part)
    return { layers_by_mode: mis['layers_by_mode'], layers: mis['layers'], splines: mis['splines'], objs: objs };
  }
return { buildPlacements };
})();
const P_D = (() => {
  function pyRound(x, n) { const m = Math.pow(10, n), y = x * m; let r = Math.round(y); if (Math.abs(y - Math.trunc(y)) === 0.5) r = 2 * Math.round(y / 2); return r / m; }

  function A_latin1(b) { let s = ''; for (let i = 0; i < b.length; i++) s += String.fromCharCode(b[i]); return s; }
  function A_strip(s) { return s.replace(/^\s+/, '').replace(/\s+$/, ''); }
  function A_dv(b) { return new DataView(b.buffer, b.byteOffset, b.byteLength); }

  function parseHitmap(h) {
    const dv = A_dv(h);
    const nv = dv.getUint16(0);
    const v = [];
    for (let i = 0; i < nv * 3; i++) v.push(dv.getFloat32(2 + i * 4));
    let o = 2 + nv * 12;
    const npoly = dv.getUint16(o); o += 2;
    const polys = [];
    while (o < h.length) {
      const k = h[o];
      const n = dv.getUint16(o + 1);
      const pl = [k];
      for (let i = 0; i < n; i++) pl.push(dv.getUint16(o + 3 + i * 2));
      polys.push(pl);
      o += 3 + 2 * n;
    }
    return [v, polys, (polys.length === npoly && o === h.length)];
  }

  function buildHit(ibiChunks, info) {
    const hit = [], hit_kind = [], camhit = [], water = [];

    function A_find(name) {
      for (let i = 0; i < ibiChunks.length; i++) if (ibiChunks[i].name === name) return ibiChunks[i].payload;
      return null;
    }

    const ib = A_find('IBITSU');
    if (ib && ib.length > 0) {
      const dv = A_dv(ib);
      const n = dv.getUint16(0);
      for (let q = 0; q < n; q++) {
        const o = 2 + 21 * q;
        const nm = A_strip(A_latin1(ib.subarray(o, o + 16)));
        const off = dv.getUint32(o + 17);
        const fc = dv.getUint16(off);
        const fl = [];
        for (let i = 0; i < fc; i++) fl.push(dv.getFloat32(off + 2 + i * 4));
        if (Object.prototype.hasOwnProperty.call(info, nm)) {
          const pts = [];
          for (let k = 0; k < fc - 2; k += 3) pts.push([pyRound(fl[k], 3), pyRound(fl[k + 1], 3), pyRound(-fl[k + 2], 3)]);
          info[nm].ibi = pts;
        }
      }
    }

    const map = parseHitmap(A_find('HIT_MAP'));
    const hv = map[0], hp = map[1];
    for (let p = 0; p < hp.length; p++) {
      const pl = hp[p];
      const ix = pl.slice(1);
      for (let i = 1; i < ix.length - 1; i++) {
        hit_kind.push(pl[0]);
        const ks = [ix[0], ix[i], ix[i + 1]];
        for (let j = 0; j < 3; j++) {
          const k = ks[j];
          hit.push(pyRound(hv[k * 3], 3), pyRound(hv[k * 3 + 1], 3), pyRound(-hv[k * 3 + 2], 3));
        }
      }
    }

    const cam = parseHitmap(A_find('HIT_CAM'));
    const cv = cam[0], cp = cam[1];
    for (let p = 0; p < cp.length; p++) {
      const pl = cp[p];
      const ix = pl.slice(1);
      for (let i = 1; i < ix.length - 1; i++) {
        const ks = [ix[0], ix[i], ix[i + 1]];
        for (let j = 0; j < 3; j++) {
          const k = ks[j];
          camhit.push(pyRound(cv[k * 3], 3), pyRound(cv[k * 3 + 1], 3), pyRound(-cv[k * 3 + 2], 3));
        }
      }
    }

    const wc = A_find('HIT_WAT');
    if (wc && wc.length > 0) {
      const wat = parseHitmap(wc);
      const wv = wat[0], wp = wat[1];
      for (let p = 0; p < wp.length; p++) {
        const pl = wp[p];
        const ix = pl.slice(1);
        for (let i = 1; i < ix.length - 1; i++) {
          const ks = [ix[0], ix[i], ix[i + 1]];
          for (let j = 0; j < 3; j++) {
            const k = ks[j];
            water.push(pyRound(wv[k * 3], 3), pyRound(wv[k * 3 + 1], 3), pyRound(-wv[k * 3 + 2], 3));
          }
        }
      }
    }

    return { hit: hit, hit_kind: hit_kind, camhit: camhit, water: water };
  }
return { buildHit };
})();
const P_E = (() => {
  function pyRound(x, n) { const m = Math.pow(10, n), y = x * m; let r = Math.round(y); if (Math.abs(y - Math.trunc(y)) === 0.5) r = 2 * Math.round(y / 2); return r / m; }

  function A_latin1(c) { let s = ''; for (let i = 0; i < c.length; i++) s += String.fromCharCode(c[i]); return s; }

  function A_strip(s) { return s.replace(/^[\s\x1c\x1d\x1e\x1f\x85]+/, '').replace(/[\s\x1c\x1d\x1e\x1f\x85]+$/, ''); }

  function A_map_loc_names(c) {
    const n = (c[0] << 8) | c[1];
    const out = [];
    for (let k = 0; k < n; k++) out.push(A_strip(A_latin1(c.subarray(2 + 8 * k, 10 + 8 * k))));
    return out;
  }

  function buildGround(mapChunks, mdlParse) {
    const tris = [];
    let keep = null;
    for (let i = 0; i < mapChunks.length; i++) {
      const e_ = mapChunks[i];
      if (e_.name === 'MAP_LOC') { keep = new Set(A_map_loc_names(e_.payload)); break; }
    }
    for (let i = 0; i < mapChunks.length; i++) {
      const ch = mapChunks[i];
      if (ch.type !== 2) continue;
      if (keep !== null && !keep.has(ch.name)) continue;
      const m = mdlParse(ch.payload);
      const v = m.pos;
      for (let si = 0; si < m.subs.length; si++) {
        const idx = m.subs[si].tris;
        for (let j = 0; j < idx.length; j += 3) {
          const a = v[idx[j]], bb = v[idx[j + 1]], c = v[idx[j + 2]];
          const ux = bb[0] - a[0], uy = bb[1] - a[1], uz = bb[2] - a[2];
          const vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
          const nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
          const l = Math.sqrt(nx * nx + ny * ny + nz * nz);
          if (l > 0 && Math.abs(ny / l) > 0.7) {
            tris.push(pyRound(a[0], 2), pyRound(a[1], 2), pyRound(a[2], 2));
            tris.push(pyRound(bb[0], 2), pyRound(bb[1], 2), pyRound(bb[2], 2));
            tris.push(pyRound(c[0], 2), pyRound(c[1], 2), pyRound(c[2], 2));
          }
        }
      }
    }
    return tris;
  }

  function applyCatch(info, mis, target) {
    const mf = mis.mission_floats;
    if (target in info) {
      const t_ = info[target];
      const V_ = t_['boxvol'] * t_['vol_ratio'];
      const d_eq = 200 * Math.pow(3 * V_ / (4 * Math.PI), 1 / 3);
      const g_ = (mf[9] > 0 && d_eq > 0) ? Math.pow(d_eq / mf[9], 3) : 1.0;
      mis['catch_g'] = g_;
      for (const k_ in info) {
        const v_ = info[k_];
        v_['catch_goal_mm'] = pyRound(2000 * Math.pow(3 * v_['boxvol'] * v_['vol_ratio'] / g_ / (4 * Math.PI), 1 / 3), 1);
      }
    }
    if (!(target in info)) {
      let cand = Object.keys(info).filter(function (n) { return n.startsWith(target); });
      if (!cand.length) cand = Object.keys(info).filter(function (n) { return target.startsWith(n); });
      mis['target'] = cand.length ? cand[0] : target;
    }
  }
return { buildGround, applyCatch };
})();

const latin1 = (u8, a, b) => { let s = ''; for (let i = a; i < b; i++) s += String.fromCharCode(u8[i]); return s; };
const need = (n) => (typeof module !== 'undefined' && module.exports ? require('./imp_' + n + '.js') : globalThis['KImp_' + n]);
function namesEn(chunks, st) {
  const ch = chunks.find(c => c.name === 'MONONA' + String(parseInt(st.slice(1), 10) - 1).padStart(2, '0')), out = []; if (!ch) return out;
  const p = ch.payload, dv = new DataView(p.buffer, p.byteOffset, p.byteLength), cnt = dv.getUint32(4), pool = 8 + 8 * cnt, td = new TextDecoder('utf-8');
  for (let k = 0; k < cnt; k++) { const o = dv.getUint32(8 + 8 * k), l = dv.getUint32(12 + 8 * k); out.push(td.decode(p.subarray(pool + o, pool + o + l)).replace(/\0/g, '').trim()); }
  return out;
}
// placement records at full precision (imp_stage.js rounds them)
function parseMloc(c) {
  const dv = new DataView(c.buffer, c.byteOffset, c.byteLength), n = dv.getUint16(0), names = []; for (let i = 0; i < n; i++) names.push(latin1(c, 2 + 16 * i, 18 + 16 * i).replace(/\s+$/, ''));
  let o = 2 + 16 * n; const m = dv.getUint16(o), recs = []; o += 2;
  for (let i = 0; i < m; i++) { const v = []; for (let k = 0; k < 6; k++) v.push(dv.getFloat32(o + 2 + 4 * k, true)); recs.push({ name: names[dv.getUint16(o)], pos: v.slice(0, 3), rot: v.slice(3) }); o += 26; }
  return [names, recs, c.length - o];
}
async function build(app, K, ctx) {
  const files = {}, list = app.list(), mdlParse = need('models').mdlParse, parseMonolist = need('stage').parseMonolist, rd = async n => K.datParse(await app.read(n));
  const mn = await rd('English.lproj/MONONAME.dat');
  for (const st of list.filter(f => /^S\d{3}MIS\.dat$/.test(f)).map(f => f.slice(0, 4)).sort()) {
    if (ctx && ctx.only && !ctx.only.includes(st)) continue;
    const mis = P_A.buildMis(P_A.misSections((await rd(st + 'MIS.dat'))[0].payload)), target = mis.target;
    const mlst = await rd(st + 'MLST.dat'), mons = parseMonolist(mlst.find(c => c.name === 'MONOLIST').payload), have = {};
    for (const c of await rd(st + 'OBJM.dat')) if (c.type === 2) have[c.name] = mdlParse(c.payload);
    const info = P_C.buildInfo(mons, namesEn(mn, st), mlst, have), pl = P_B.buildPlacements(await rd(st + 'MLOC.dat'), info, parseMloc);
    mis.layers_by_mode = pl.layers_by_mode; mis.layers = pl.layers; mis.splines = pl.splines;
    const h = P_D.buildHit(await rd(st + 'IBI.dat'), info), tris = P_E.buildGround(await rd(st + 'MAPM.dat'), mdlParse); P_E.applyCatch(info, mis, target);
    files['data/' + st + '/play.json'] = JSON.stringify({ mis, info, objs: pl.objs, tris, hit: h.hit, hit_kind: h.hit_kind, camhit: h.camhit, water: h.water });
  }
  return files;
}
const api = { build };
(typeof window !== 'undefined' ? window : globalThis).KImp_play = api;
if (typeof module !== 'undefined' && module.exports) module.exports = api;
})();
