function decodeCaf(u8) {
  if (!(u8 instanceof Uint8Array)) throw new Error('decodeCaf: expected a Uint8Array');
  const len = u8.byteLength;
  if (len < 8) throw new Error('decodeCaf: file too small');
  const dv = new DataView(u8.buffer, u8.byteOffset, u8.byteLength);

  function fourcc(off) {
    const v = dv.getUint32(off, false);
    return String.fromCharCode((v >>> 24) & 0xff, (v >>> 16) & 0xff, (v >>> 8) & 0xff, v & 0xff);
  }
  function readSize(off) {
    const hi = dv.getInt32(off, false);
    const lo = dv.getUint32(off + 4, false);
    return hi * 4294967296 + lo;
  }

  let sampleRate = 0;
  let formatID = '';
  let formatFlags = 0;
  let bytesPerPacket = 0;
  let framesPerPacket = 0;
  let channels = 0;
  let bits = 0;
  let haveDesc = false;
  let audioOff = -1;
  let audioLen = 0;

  let pos = 8;
  while (pos + 12 <= len) {
    const type = fourcc(pos);
    const size = readSize(pos + 4);
    const body = pos + 12;
    let bodyLen;
    if (size < 0) {
      if (type === 'data') bodyLen = len - body;
      else bodyLen = 0;
    } else {
      bodyLen = size;
    }
    if (bodyLen > len - body) bodyLen = len - body;

    if (type === 'desc') {
      if (!haveDesc) {
        if (bodyLen < 32) throw new Error('decodeCaf: truncated desc chunk');
        sampleRate = dv.getFloat64(body, false);
        formatID = fourcc(body + 8);
        formatFlags = dv.getUint32(body + 12, false);
        bytesPerPacket = dv.getUint32(body + 16, false);
        framesPerPacket = dv.getUint32(body + 20, false);
        channels = dv.getUint32(body + 24, false);
        bits = dv.getUint32(body + 28, false);
        haveDesc = true;
      }
    } else if (type === 'data') {
      if (audioOff < 0) {
        if (bodyLen < 4) throw new Error('decodeCaf: truncated data chunk');
        audioOff = body + 4;
        audioLen = bodyLen - 4;
      }
    }

    if (size < 0 && type !== 'data') break;
    pos = body + bodyLen;
  }

  if (!haveDesc) throw new Error('decodeCaf: missing desc chunk');
  if (audioOff < 0) throw new Error('decodeCaf: missing data chunk');
  if (!(sampleRate > 0)) throw new Error('decodeCaf: invalid sample rate');
  if (!(channels > 0)) throw new Error('decodeCaf: invalid channel count');

  let frames = 0;
  let data;

  if (formatID === 'lpcm') {
    if (bits === 16) {
      frames = Math.floor(audioLen / (channels * 2));
      const little = (formatFlags & 2) !== 0;
      data = new Array(channels);
      for (let c = 0; c < channels; c++) data[c] = new Float32Array(frames);
      for (let i = 0; i < frames; i++) {
        const off = audioOff + i * channels * 2;
        for (let c = 0; c < channels; c++) {
          data[c][i] = dv.getInt16(off + c * 2, little) / 32768;
        }
      }
    } else if (bits === 8) {
      frames = Math.floor(audioLen / channels);
      data = new Array(channels);
      for (let c = 0; c < channels; c++) data[c] = new Float32Array(frames);
      for (let i = 0; i < frames; i++) {
        const off = audioOff + i * channels;
        for (let c = 0; c < channels; c++) {
          data[c][i] = dv.getInt8(off + c) / 128;
        }
      }
    } else {
      throw new Error('decodeCaf: unsupported lpcm bit depth ' + bits);
    }
  } else if (formatID === 'ima4') {
    const groups = Math.floor(audioLen / (channels * 34));
    frames = groups * 64;
    data = new Array(channels);
    for (let c = 0; c < channels; c++) data[c] = new Float32Array(frames);
    const st = []; for (let c = 0; c < channels; c++) st.push({ pred: 0, idx: 0 });
    for (let g = 0; g < groups; g++) {
      for (let c = 0; c < channels; c++) {
        decodeIma4Packet(u8, audioOff + (g * channels + c) * 34, data[c], g * 64, st[c]);
      }
    }
  } else {
    throw new Error('decodeCaf: unsupported formatID "' + formatID + '"');
  }

  return { sampleRate: sampleRate, channels: channels, frames: frames, data: data };
}

const IMA_STEP = new Int32Array([
  7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19,
  21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55,
  60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157,
  173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449,
  494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282,
  1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660,
  4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442,
  11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794,
  32767
]);

const IMA_INDEX = new Int32Array([-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8]);

// Like ffmpeg (which made the checked-in audio): the running predictor is kept when the header has the same step index and a predictor within 0x7f of it; otherwise the header is taken.
function decodeIma4Packet(src, srcOff, dst, dstOff, st) {
  const header = (src[srcOff] << 8) | src[srcOff + 1];
  let p9 = header >>> 7;
  if (p9 > 255) p9 -= 512;
  let pred = p9 << 7;
  let idx = header & 0x7f;
  if (idx > 88) idx = 88;
  if (!(idx === st.idx && Math.abs(pred - st.pred) <= 0x7f)) { st.idx = idx; st.pred = pred; }
  pred = st.pred; idx = st.idx;
  const base = srcOff + 2;
  for (let f = 0; f < 64; f++) {
    const b = src[base + (f >> 1)];
    const nib = (f & 1) ? (b >>> 4) : (b & 0x0f);
    const step = IMA_STEP[idx];
    let diff = step >> 3;
    if (nib & 4) diff += step;
    if (nib & 2) diff += step >> 1;
    if (nib & 1) diff += step >> 2;
    if (nib & 8) pred -= diff; else pred += diff;
    if (pred > 32767) pred = 32767;
    else if (pred < -32768) pred = -32768;
    idx += IMA_INDEX[nib & 7];
    if (idx < 0) idx = 0;
    else if (idx > 88) idx = 88;
    dst[dstOff + f] = pred / 32768;
  }
  st.pred = pred; st.idx = idx;
}

const api = { decodeCaf };
(typeof window !== 'undefined' ? window : globalThis).KImp_caf = api;
if (typeof module !== 'undefined' && module.exports) module.exports = api;
