// Paints T_sky_storm.hdr for Blackridge: a closed thunderhead with no moon and no gaps, only the ragged underside of the
// cloud. Lightning lights it by raising the picture's level, so the shape matters more in a flash than between them.
//   node storm-sky.cjs [preview.png]      needs nothing but Node; Ultra/storm.py imports the result
const fs = require('fs'), path = require('path'), zlib = require('zlib');
const W = 2048, H = W / 2, OUT = path.join(__dirname, 'Maps'); fs.mkdirSync(OUT, { recursive: true });
const sm = (a, b, x) => { const t = Math.min(1, Math.max(0, (x - a) / (b - a))); return t * t * (3 - 2 * t); };
const P = new Uint8Array(512), r = (() => { let s = 20261230; return () => (s = Math.imul(s ^ s >>> 15, 0x2c1b3c6d) + 0x9e3779b9 | 0, ((s ^ s >>> 13) >>> 0) / 4294967296); })();
for (let i = 0; i < 256; i++) P[i] = i; for (let i = 255; i > 0; i--) { const j = r() * (i + 1) | 0, t = P[i]; P[i] = P[j]; P[j] = t; } for (let i = 0; i < 256; i++) P[i + 256] = P[i];
const g = (h, x, y, z) => { h &= 15; const u = h < 8 ? x : y, v = h < 4 ? y : h === 12 || h === 14 ? x : z; return (h & 1 ? -u : u) + (h & 2 ? -v : v); }, f = t => t * t * t * (t * (t * 6 - 15) + 10), L = (a, b, t) => a + (b - a) * t;
function noise(x, y, z) {
  const X = Math.floor(x), Y = Math.floor(y), Z = Math.floor(z); x -= X; y -= Y; z -= Z; const u = f(x), v = f(y), w = f(z), A = P[X & 255] + (Y & 255), B = P[X + 1 & 255] + (Y & 255), z0 = Z & 255;
  const a = P[A & 255] + z0, b = P[A + 1 & 255] + z0, c = P[B & 255] + z0, d = P[B + 1 & 255] + z0;
  return L(L(L(g(P[a], x, y, z), g(P[c], x - 1, y, z), u), L(g(P[b], x, y - 1, z), g(P[d], x - 1, y - 1, z), u), v), L(L(g(P[a + 1], x, y, z - 1), g(P[c + 1], x - 1, y, z - 1), u), L(g(P[b + 1], x, y - 1, z - 1), g(P[d + 1], x - 1, y - 1, z - 1), u), v), w);
}
function turb(x, y, z, n, gain = .52) { let s = 0, a = 1, k = 1; for (let i = 0; i < n; i++) { s += a * noise(x * k + i * 17.3, y * k + i * 9.1, z * k + i * 5.7); a *= gain; k *= 2.03; } return s; }
const px = new Float32Array(W * H * 3); let sum = 0, area = 0;
for (let j = 0; j < H; j++) {
  const el = (.5 - (j + .5) / H) * Math.PI, up = Math.sin(el), ce = Math.cos(el), flat = ce / Math.max(up + .16, .16), far = sm(.02, .30, up), ground = .30 + .70 * sm(-.12, .05, up);
  for (let i = 0; i < W; i++) {
    const az = (i + .5) / W * 2 * Math.PI; let x = Math.cos(az) * flat, y = Math.sin(az) * flat;
    // The cloud lies on a flat ceiling, so it runs together towards the horizon; a slow churn tears its edges.
    const wx = turb(x * .9, y * .9, 3, 3), wy = turb(x * .9 + 40, y * .9, 11, 3); x += wx * .22; y += wy * .22;
    let lump = 0, a = .5, q = 1.5; for (let n = 0; n < 5; n++) { lump += a * Math.abs(noise(x * q + n * 7, y * q * 1.25, 51 + n)) * 2; a *= .55; q *= 2.1; }
    const mass = turb(x * .62, y * .62, 21, 3), rag = turb(x * 2.2, y * 3, 33, 5, .55), body = sm(-.62, .72, mass * .9 + rag * .32 + (.42 - lump) * .7);
    let l = .16 + .62 * Math.pow(body, 1.5) + .16 * rag * body; l = (l * far + .34 * (1 - far)) * ground;
    const o = (j * W + i) * 3; const t = body * far; px[o] = l * L(.54, .70, t); px[o + 1] = l * L(.72, .84, t); px[o + 2] = l * 1.05; sum += (px[o] + px[o + 1] + px[o + 2]) / 3 * ce; area += ce;
  }
}
const k = .056 / (sum / area); let peak = 0; for (let i = 0; i < px.length; i++) peak = Math.max(peak, px[i] *= k); // the same mean as the other skies
const parts = [Buffer.from(`#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y ${H} +X ${W}\n`)];
for (let j = 0; j < H; j++) {
  const row = Buffer.alloc(W * 4); for (let i = 0; i < W; i++) { const o = (j * W + i) * 3, m = Math.max(px[o], px[o + 1], px[o + 2]), e = Math.floor(Math.log2(m)) + 1, s = 256 / 2 ** e; for (let c = 0; c < 3; c++) row[c * W + i] = Math.min(255, px[o + c] * s); row[3 * W + i] = e + 128; }
  parts.push(Buffer.from([2, 2, W >> 8, W & 255])); for (let i = 0; i < W * 4; i += 128) parts.push(Buffer.from([128]), row.subarray(i, i + 128));
}
fs.writeFileSync(path.join(OUT, 'T_sky_storm.hdr'), Buffer.concat(parts)); console.log('SKY storm peak', peak.toFixed(2));
if (process.argv[2]) { // what someone looking a little upwards sees in a flash
  const w = 960, h = 540, raw = Buffer.alloc((w * 3 + 1) * h), e = .32;
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const X = x / w * 2 - 1, Y = (.5 - y / h) * 1.125, a = Math.cos(e) - Y * Math.sin(e), b = Math.sin(e) + Y * Math.cos(e), n = Math.hypot(a, X, b), i = Math.floor(((Math.atan2(X, a) / (2 * Math.PI) + 1) % 1) * W), j = Math.min(H - 1, Math.floor((.5 - Math.asin(b / n) / Math.PI) * H)); for (let c = 0; c < 3; c++) raw[y * (w * 3 + 1) + 1 + x * 3 + c] = 255 * Math.min(1, px[(j * W + i) * 3 + c] * 7) ** (1 / 2.2); }
  const tab = Array.from({ length: 256 }, (_, n) => { for (let q = 0; q < 8; q++) n = n & 1 ? 0xedb88320 ^ n >>> 1 : n >>> 1; return n >>> 0; }), crc = b => { let c = ~0; for (const v of b) c = tab[(c ^ v) & 255] ^ c >>> 8; return ~c >>> 0; };
  const chunk = (t, d) => { const b = Buffer.concat([Buffer.from(t), d]), l = Buffer.alloc(4), q = Buffer.alloc(4); l.writeUInt32BE(d.length); q.writeUInt32BE(crc(b)); return Buffer.concat([l, b, q]); }, head = Buffer.alloc(13); head.writeUInt32BE(w); head.writeUInt32BE(h, 4); head[8] = 8; head[9] = 2;
  fs.writeFileSync(process.argv[2], Buffer.concat([Buffer.from('\x89PNG\r\n\x1a\n', 'latin1'), chunk('IHDR', head), chunk('IDAT', zlib.deflateSync(raw)), chunk('IEND', Buffer.alloc(0))]));
}
