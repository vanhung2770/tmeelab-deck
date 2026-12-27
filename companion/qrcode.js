// Compact, zero-dependency QR Code generator (Byte mode, ECC Level L, Versions 1..6)
// Renders crisp SVG for LAN URLs like http://192.168.1.100:8765/mobile
(function (global) {
  const EXP = new Uint8Array(512);
  const LOG = new Uint8Array(256);
  let x = 1;
  for (let i = 0; i < 255; i++) {
    EXP[i] = x;
    LOG[x] = i;
    x <<= 1;
    if (x & 0x100) x ^= 0x11d;
  }
  for (let i = 255; i < 512; i++) EXP[i] = EXP[i - 255];

  function gfMul(a, b) {
    return a === 0 || b === 0 ? 0 : EXP[LOG[a] + LOG[b]];
  }

  function rsGenPoly(ecCount) {
    let poly = [1];
    for (let i = 0; i < ecCount; i++) {
      const next = new Array(poly.length + 1).fill(0);
      const factor = EXP[i];
      for (let j = 0; j < poly.length; j++) {
        next[j] ^= poly[j];
        next[j + 1] ^= gfMul(poly[j], factor);
      }
      poly = next;
    }
    return poly;
  }

  function rsEncode(data, ecCount) {
    const gen = rsGenPoly(ecCount);
    const rem = new Array(ecCount).fill(0);
    for (let i = 0; i < data.length; i++) {
      const factor = data[i] ^ rem[0];
      rem.shift();
      rem.push(0);
      if (factor !== 0) {
        for (let j = 0; j < ecCount; j++) {
          rem[j] ^= gfMul(gen[j + 1], factor);
        }
      }
    }
    return rem;
  }

  // Version 1..6 ECC-L single-block / 2-block specs: [totalDataBytes, ecPerBlock, numBlocks, alignCoords]
  const SPECS = {
    1: [19,  7,  1, []],
    2: [34,  10, 1, [6, 18]],
    3: [55,  15, 1, [6, 22]],
    4: [80,  20, 1, [6, 26]],
    5: [108, 26, 1, [6, 30]],
    6: [136, 18, 2, [6, 34]]
  };

  function makeQrMatrix(text) {
    const bytes = new TextEncoder().encode(text);
    let ver = 1;
    while (ver <= 6 && bytes.length + 3 > SPECS[ver][0]) ver++;
    if (ver > 6) throw new Error('Text too long for QR v1-6');

    const [totalData, ecLen, blocks, aligns] = SPECS[ver];
    const size = ver * 4 + 17;

    // Build bit stream: Byte mode (0100), 8-bit length, payload, terminator, pad
    const bits = [];
    const pushBits = (val, n) => { for (let i = n - 1; i >= 0; i--) bits.push((val >> i) & 1); };
    pushBits(0b0100, 4);
    pushBits(bytes.length, 8);
    for (const b of bytes) pushBits(b, 8);
    pushBits(0, Math.min(4, totalData * 8 - bits.length));
    while (bits.length % 8 !== 0) bits.push(0);

    const dataBytes = [];
    for (let i = 0; i < bits.length; i += 8) {
      let v = 0;
      for (let j = 0; j < 8; j++) v = (v << 1) | bits[i + j];
      dataBytes.push(v);
    }
    let padToggle = 0;
    while (dataBytes.length < totalData) {
      dataBytes.push(padToggle++ % 2 === 0 ? 0xec : 0x11);
    }

    // Split into blocks & interleave
    const bSize = Math.floor(totalData / blocks);
    const dBlocks = [], eBlocks = [];
    for (let b = 0; b < blocks; b++) {
      const slice = dataBytes.slice(b * bSize, (b + 1) * bSize);
      dBlocks.push(slice);
      eBlocks.push(rsEncode(slice, ecLen));
    }
    const codewords = [];
    for (let i = 0; i < bSize; i++) for (let b = 0; b < blocks; b++) codewords.push(dBlocks[b][i]);
    for (let i = 0; i < ecLen; i++) for (let b = 0; b < blocks; b++) codewords.push(eBlocks[b][i]);

    const mat = Array.from({ length: size }, () => new Int8Array(size).fill(-1));
    const isFunc = Array.from({ length: size }, () => new Uint8Array(size));

    function setMod(r, c, dark, fn) {
      if (r < 0 || c < 0 || r >= size || c >= size) return;
      mat[r][c] = dark ? 1 : 0;
      if (fn) isFunc[r][c] = 1;
    }

    // Finder patterns + separators
    function drawFinder(r0, c0) {
      for (let dr = -1; dr <= 7; dr++) {
        for (let dc = -1; dc <= 7; dc++) {
          const r = r0 + dr, c = c0 + dc;
          if (r < 0 || c < 0 || r >= size || c >= size) continue;
          const inOuter = dr >= 0 && dr <= 6 && dc >= 0 && dc <= 6;
          const dark = inOuter && (
            dr === 0 || dr === 6 || dc === 0 || dc === 6 ||
            (dr >= 2 && dr <= 4 && dc >= 2 && dc <= 4)
          );
          setMod(r, c, dark, true);
        }
      }
    }
    drawFinder(0, 0);
    drawFinder(0, size - 7);
    drawFinder(size - 7, 0);

    // Alignment patterns
    for (const ar of aligns) {
      for (const ac of aligns) {
        if ((ar === 6 && ac === 6) || (ar === 6 && ac === size - 7) || (ar === size - 7 && ac === 6)) continue;
        for (let dr = -2; dr <= 2; dr++) {
          for (let dc = -2; dc <= 2; dc++) {
            const dark = Math.max(Math.abs(dr), Math.abs(dc)) !== 1;
            setMod(ar + dr, ac + dc, dark, true);
          }
        }
      }
    }

    // Timing patterns
    for (let i = 8; i < size - 8; i++) {
      if (!isFunc[6][i]) setMod(6, i, i % 2 === 0, true);
      if (!isFunc[i][6]) setMod(i, 6, i % 2 === 0, true);
    }

    // Dark module & reserve format info areas
    setMod(size - 8, 8, true, true);
    for (let i = 0; i <= 8; i++) {
      if (!isFunc[8][i]) isFunc[8][i] = 1;
      if (!isFunc[i][8]) isFunc[i][8] = 1;
    }
    for (let i = size - 8; i < size; i++) {
      isFunc[8][i] = 1;
      isFunc[i][8] = 1;
    }

    // Place data bits in zigzag
    const allBits = [];
    for (const cw of codewords) for (let b = 7; b >= 0; b--) allBits.push((cw >> b) & 1);
    let bitIdx = 0;
    for (let right = size - 1; right >= 1; right -= 2) {
      if (right === 6) right = 5;
      const upward = ((right + 1) & 2) === 0;
      for (let vert = 0; vert < size; vert++) {
        const r = upward ? (size - 1 - vert) : vert;
        for (let j = 0; j < 2; j++) {
          const c = right - j;
          if (!isFunc[r][c]) {
            mat[r][c] = bitIdx < allBits.length ? allBits[bitIdx++] : 0;
          }
        }
      }
    }

    // Apply Mask 0 ((r + c) % 2 === 0) + Format Info for ECC-L (01) + Mask 0 (000) -> 0x77C4
    const mask = 0;
    for (let r = 0; r < size; r++) {
      for (let c = 0; c < size; c++) {
        if (!isFunc[r][c] && ((r + c) % 2 === 0)) {
          mat[r][c] ^= 1;
        }
      }
    }

    // Compute 15-bit format string for ECC-L (01) and mask 0 (000)
    const fmtData = (0b01 << 3) | mask;
    let rem = fmtData;
    for (let i = 0; i < 10; i++) rem = (rem << 1) ^ ((rem >> 9) * 0x537);
    const fmtBits = ((fmtData << 10) | rem) ^ 0x5412;

    for (let i = 0; i <= 5; i++) mat[8][i] = (fmtBits >> (14 - i)) & 1;
    mat[8][7] = (fmtBits >> 8) & 1;
    mat[8][8] = (fmtBits >> 7) & 1;
    mat[7][8] = (fmtBits >> 6) & 1;
    for (let i = 9; i < 15; i++) mat[14 - i][8] = (fmtBits >> (14 - i)) & 1;

    for (let i = 0; i < 8; i++) mat[8][size - 1 - i] = (fmtBits >> i) & 1;
    for (let i = 8; i < 15; i++) mat[size - 15 + i][8] = (fmtBits >> i) & 1;

    return mat;
  }

  function renderQrSvg(text, px = 210) {
    const mat = makeQrMatrix(text);
    const n = mat.length;
    const pad = 4;
    const total = n + pad * 2;
    let rects = '';
    for (let r = 0; r < n; r++) {
      for (let c = 0; c < n; c++) {
        if (mat[r][c] === 1) rects += `<rect x="${c + pad}" y="${r + pad}" width="1" height="1"/>`;
      }
    }
    return `<svg xmlns="http://www.w3.org/2000/svg" width="${px}" height="${px}" viewBox="0 0 ${total} ${total}" shape-rendering="crispEdges"><rect width="${total}" height="${total}" rx="2" fill="#ffffff"/><g fill="#0f172a">${rects}</g></svg>`;
  }

  global.TmeQR = { makeQrMatrix, renderQrSvg };
})(typeof window !== 'undefined' ? window : globalThis);
