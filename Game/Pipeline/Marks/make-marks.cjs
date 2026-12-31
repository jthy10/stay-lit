// Paints what a shot leaves behind: 16 kinds of surface, four of each, on one sheet of 8 by 8 cells.
//   node make-marks.cjs [preview.png]      needs nothing but Node; import.py brings the result in
// Maps/T_MarkShape.tga   R the hole, G broken and bare, B soot, A thrown dust, chips and cracks
// Maps/T_MarkRelief.tga  RG slope of the surface, B light and dark in the broken part, A how hot a molten mark is there
// The order of the kinds is EMark in Source/StayLit/GunFX.cpp. V runs along the grain of wood.
const fs = require('fs'), path = require('path'), zlib = require('zlib');
const C = 256, N = 8, W = C * N, OUT = path.join(__dirname, 'Maps'); fs.mkdirSync(OUT, { recursive: true });
const cl = (x, a = 0, b = 1) => Math.min(b, Math.max(a, x)), sm = (a, b, x) => { const t = cl((x - a) / (b - a)); return t * t * (3 - 2 * t); }, mix = (a, b, t) => a + (b - a) * t;
const hash = (x, y, z) => { let h = Math.imul(x, 374761393) ^ Math.imul(y, 668265263) ^ Math.imul(z, 1274126177); h = Math.imul(h ^ h >>> 13, 1103515245); h = Math.imul(h ^ h >>> 16, 0x2c1b3c6d); return ((h ^ h >>> 15) >>> 0) / 4294967296; };
const fd = t => t * t * (3 - 2 * t);
function vn(x, y, z) { const X = Math.floor(x), Y = Math.floor(y), u = fd(x - X), v = fd(y - Y); return mix(mix(hash(X, Y, z), hash(X + 1, Y, z), u), mix(hash(X, Y + 1, z), hash(X + 1, Y + 1, z), u), v); }
function fb(x, y, z, o = 4) { let s = 0, a = .5, t = 0; for (let i = 0; i < o; i++) { s += a * vn(x, y, z + i * 19); t += a; a *= .5; x = x * 2.03 + 11.7; y = y * 2.03 + 5.3; } return s / t; }
function cells(x, y, z) { const X = Math.floor(x), Y = Math.floor(y); let a = 9, b = 9, id = 0; for (let j = -1; j < 2; j++) for (let i = -1; i < 2; i++) { const px = X + i + .15 + .7 * hash(X + i, Y + j, z), py = Y + j + .15 + .7 * hash(X + i, Y + j, z + 7), d = Math.hypot(x - px, y - py); if (d < a) { b = a; a = d; id = hash(X + i, Y + j, z + 13); } else if (d < b) b = d; } return [a, b - a, id]; }
const rnd = s => { let i = 0; return () => hash(s, i++, 991); };

// Everything about one mark that does not change from pixel to pixel.
function plan(kind, v) {
  const s = kind * 40 + v * 7 + 3, r = rnd(s), q = { s, r0: .90 + .22 * r(), ox: (r() - .5) * .03, oy: (r() - .5) * .03, cracks: [], bits: [], planes: [] };
  const many = { 0: 3, 1: 4, 2: 6, 10: 9, 11: 12, 13: 7 }[kind] || 0, far = { 0: .5, 1: .55, 2: .8, 10: .85, 11: .92, 13: .8 }[kind] || 0;
  for (let i = 0; i < many; i++) q.cracks.push({ a: (i + r() * .75) / many * 6.283, l: far * (.5 + .5 * r()), w: .010 + .008 * r(), z: 300 + i });
  for (let i = 0; i < 90; i++) { const a = r() * 6.283, d = .22 + .68 * Math.pow(r(), 1.5); q.bits.push({ x: Math.cos(a) * d, y: Math.sin(a) * d, a, s: (.008 + .026 * r() * r()) * (1.25 - d), e: 1 + 1.6 * r(), k: r() }); }
  for (let i = 0; i < 9; i++) { const a = (i + r()) / 9 * 6.283; q.planes.push({ x: Math.cos(a), y: Math.sin(a), k: .75 + .6 * r(), t: r() }); }
  return q;
}
// The shape at one point: hole, bare, soot, dust, tone, height, heat.
function at(kind, q, x, y) {
  x -= q.ox; y -= q.oy; const z = q.s, r = Math.hypot(x, y), a = Math.atan2(y, x), cx = Math.cos(a), sy = Math.sin(a), rays = (k, o = 3, n = 0) => fb(cx * k + 40, sy * k + 40, z + 50 + n, o) - .5, ring = (k, o = 3, n = 0) => .4 * (fb(cx * 1.3 + 40, sy * 1.3 + 40, z + 50 + n, 2) - .5) + .85 * (fb(x * k * 2.1 + 70, y * k * 2.1 + 70, z + 55 + n, o) - .5), fine = fb(x * 22 + 60, y * 22 + 60, z + 1), big = fb(x * 4 + 30, y * 4 + 30, z + 2);
  let hole = 0, bare = 0, soot = 0, dust = 0, tone = .5, h = 0, heat = 0;
  const burn = (from, to, k = 1) => k * (1 - sm(from, to, r * (1 + rays(3.2) * .75 + rays(11, 2, 5) * .35))) * (.90 + .45 * (big - .5) + .45 * (fine - .5));
  const core = (R, j = .5) => 1 - sm(R * .82, R * 1.12, r * (1 + ring(3, 3, 9) * j));
  let crack = 0; for (const k of q.cracks) { const c = Math.cos(k.a), s = Math.sin(k.a), u = x * c + y * s; if (u < .05) continue; const w = -x * s + y * c + (fb(u * 7 + 9, 3, k.z + z) - .5) * .13 * sm(.05, .4, u); crack = Math.max(crack, (1 - sm(k.w * .4, k.w * 1.3, Math.abs(w) / Math.max(.25, 1 - u / k.l))) * (1 - sm(k.l * .8, k.l, u))); }
  let bits = 0, bh = 0; for (const b of q.bits) { const dx = x - b.x, dy = y - b.y, R = b.s * b.e; if (dx * dx + dy * dy > R * R * 1.6) continue; const c = Math.cos(b.a), s = Math.sin(b.a), u = (dx * c + dy * s) / b.e, w = -dx * s + dy * c, d = Math.hypot(u, w) / b.s, m = 1 - sm(.6, 1.05, d); bits = Math.max(bits, m); bh = Math.max(bh, m * b.s * .8); }
  // A bowl broken out in flat facets, its edge set by whichever facet reaches farthest.
  const bowl = (R, jag, deep) => { let e = 0, t = .5; for (const p of q.planes) { const d = (x * p.x + y * p.y) * p.k; if (d > e) { e = d; t = p.t; } } const d = mix(r, e, .55) * (1 + ring(5, 4, 3) * jag) + (fine - .5) * .05; return { d, t, in: 1 - sm(R - .022, R + .010, d), h: -deep * (1 - sm(0, R, d)) - deep * .30 * (1 - sm(R - .03, R + .004, d)) }; };
  const R = q.r0;
  if (kind === 0 || kind === 1 || kind === 12) { // brick; stone and concrete; asphalt
    const b = bowl((kind === 0 ? .33 : kind === 1 ? .31 : .30) * R, kind === 12 ? .95 : .8, .15); hole = core(.088); bare = b.in; h = b.h + (fine - .5) * .02;
    const g = cells(x * (kind === 12 ? 17 : 26) + 90, y * (kind === 12 ? 17 : 26) + 90, z); tone = kind === 12 ? mix(.12, 1, g[2] * g[2]) * sm(.02, .16, g[1]) : cl(.42 + (b.t - .5) * .5 + (fine - .5) * .7 + sm(.6, 1, b.d / .33) * .22); if (kind === 12) h += .02 * sm(0, .3, g[1]) * bare;
    const more = bowl(.46 * R, 1.3, 0); const flake = more.in * sm(.70, .76, big + fine * .25) * (1 - bare); bare = Math.max(bare, flake * .9); h -= flake * .03; soot = burn(.20, .82, .95); dust = Math.max(bits * .85, crack, burn(.3, .9, .30)); h += bh * .5 - crack * .03;
  } else if (kind === 2) { // plaster: a flake as big as a hand lifts off round a small hole
    const b = bowl(.42 * R, 1.25, .05), in2 = bowl(.24 * R, .9, .11); hole = core(.085); bare = b.in; h = b.h + in2.h * in2.in + (fine - .5) * .015; tone = cl(mix(.80, .30, in2.in) + (fine - .5) * .5 + (b.t - .5) * .15); soot = burn(.16, .74, .82); dust = Math.max(crack, bits * .7, burn(.3, .9, .22)); h -= crack * .03;
  } else if (kind === 3 || kind === 4) { // sheet metal, painted or bare: dented in, paint gone round the hole, scorched outside that
    const e = r * (1 + ring(6, 4) * .42), edge = (kind === 3 ? .245 : .215) * R; hole = 1 - sm(.092, .112, r * (1 + ring(4, 3, 2) * .28)); bare = 1 - sm(edge - .012, edge + .010, e); h = -.20 * Math.exp(-r * r / .055) - .05 * Math.exp(-r * r / .3) + .035 * Math.exp(-Math.pow((r - .125) / .022, 2));
    tone = cl(.62 + .25 * Math.sin(a * 9 + q.s) * sm(.25, .1, r) + (fb(cx * 14 + 9, sy * 14 + 9, z + 4) - .5) * .8 - .3 * sm(.17, .25, r)); const chip = (1 - sm(.0, .035, Math.abs(e - edge * 1.5) - .02)) * sm(.60, .70, fb(x * 11 + 7, y * 11 + 7, z + 6)); bare = Math.max(bare, chip * .95); soot = burn(.24, .74, 1); dust = 0; h -= (1 - sm(edge - .012, edge + .006, e)) * .012;
  } else if (kind === 5) { // wood: torn open along the grain, pale fibres standing out of it
    const fib = vn(x * 46 + 200, y * 2.2 + 50, z) * .6 + vn(x * 95 + 100, y * 4 + 20, z + 3) * .4, len = .20 + .46 * Math.pow(vn(x * 24 + 80, y > 0 ? 3 : 9, z + 8), 1.6), wide = .17 * R * (1 - .72 * sm(.05, .62, Math.abs(y)));
    hole = 1 - sm(.80, 1.12, Math.hypot(x / .078, y / .118) * (1 + ring(4, 3) * .45)); bare = (1 - sm(wide - .018, wide + .012, Math.abs(x) + (fib - .5) * .06)) * (1 - sm(len - .03, len + .03, Math.abs(y))); tone = cl(.30 + fib * .75 - .35 * (1 - sm(.08, .2, r))); h = -.10 * bare * (1 - sm(0, .5, r)) + bare * (fib - .4) * .07 - .12 * (1 - sm(.06, .16, r)); soot = burn(.12, .60, .85);
    const slit = (1 - sm(.0, .010, Math.abs(x - q.ox * 4 + (vn(y * 5 + 9, 2, z) - .5) * .05))) * (1 - sm(.4, .8, Math.abs(y))); dust = Math.max(slit * .9, bits * .45); h -= slit * .03;
  } else if (kind === 6 || kind === 7 || kind === 8) { // earth, mud, gravel: a scooped pit and what flew out of it
    const e = r * (1 + ring(3, 4) * .6), R0 = .30 * R, pit = 1 - sm(R0 * .35, R0 * 1.15, e), lip = Math.exp(-Math.pow((e - R0 * 1.3) / .075, 2)); hole = (1 - sm(.03, .16, e)) * .85; bare = Math.max(pit, lip * .75 * sm(.35, .6, big + fine * .3)); h = -.17 * pit + .055 * lip;
    const g = cells(x * (kind === 8 ? 12 : 24) + 90, y * (kind === 8 ? 12 : 24) + 90, z); tone = kind === 8 ? cl(g[2] * .8 + .2) * sm(.01, .13, g[1]) : cl(.25 + fine * .7 + lip * .2); h += (kind === 8 ? .045 : .022) * sm(0, .25, g[1]) * Math.max(bare, .4 * lip) + bh;
    const ray = sm(.52, .74, fb(cx * 7 + 9, sy * 7 + 9, z + 12)) * (1 - sm(.35, .92, r)) * sm(.2, .34, r); dust = Math.max(bits, ray * (kind === 7 ? .9 : .55), bare); if (kind === 7) h += ray * .03; soot = burn(.16, .66, .62);
  } else if (kind === 9) { // snow: a clean deep hole, loose snow round it, a little powder smoke
    const e = r * (1 + ring(4, 4) * .5), pit = 1 - sm(.12, .30 * R, e), lip = Math.exp(-Math.pow((e - .34) / .06, 2)); hole = (1 - sm(.02, .17, e)) * .75; bare = pit; tone = cl(.80 - .55 * (1 - sm(.05, .28, e)) + (fine - .5) * .3); h = -.20 * pit + .05 * lip + bh * 1.3 + lip * (fine - .5) * .05; dust = Math.max(lip * .85, bits * .9); soot = burn(.14, .62, .55) * (.4 + .9 * sm(.45, .6, fine));
  } else if (kind === 10 || kind === 11) { // ice and glass: a star of cracks round a crushed white ring
    const crush = 1 - sm(.12, (kind === 11 ? .20 : .26) * R, r * (1 + ring(8, 3) * .7)); hole = core(kind === 11 ? .095 : .07, .8); let hoop = 0; for (const R1 of [.30, .47, .68]) { const w = Math.abs(r - R1 * (1 + rays(2.2, 2, R1 * 100 | 0) * .4)); hoop = Math.max(hoop, (1 - sm(.003, .013, w)) * sm(.46, .56, fb(cx * 3 + 5, sy * 3 + 5, z + 70 + (R1 * 50 | 0), 2))); }
    bare = Math.max(crush, crack, hoop * .85); const s = cells(cx * 5 + 30, sy * 5 + 30 + r * 2, z); tone = cl(.6 + fine * .5); h = -.08 * crush - crack * .05 - hoop * .04 + (s[2] - .5) * .10 * x * (1 - sm(.3, .8, r)); dust = bits * .5; soot = burn(.10, .46, .5);
  } else if (kind === 13) { // glazed tile: shells of glaze gone, biscuit under them, straight cracks
    const b = bowl(.34 * R, .35, .10); hole = core(.085); bare = b.in; h = b.h + Math.sin(b.d * 60) * .006 * bare; tone = cl(.72 + (b.t - .5) * .35 + (fine - .5) * .35 - .3 * (1 - sm(.08, .2, r))); dust = Math.max(crack, bits * .7); h -= crack * .04; soot = burn(.2, .74, .88);
  } else if (kind === 14) { // the ray gun: a puddle that ran, blistered at the edge, wide char
    const run = y > 0 ? 0 : sm(.56, .75, vn(x * 13 + 90, 5, z)) * (1 - sm(.18, .34 + .34 * vn(x * 13 + 90, 9, z), -y)) * (1 - sm(.10, .24, Math.abs(x))); const e = r * (1 + ring(3, 3) * .5), pool = Math.max(1 - sm(.25 * R, .29 * R, e), run), g = cells(x * 13 + 90, y * 13 + 90, z);
    hole = (1 - sm(.05, .19, e)) * .9; bare = pool; tone = cl(.25 + .5 * fine); const lip = Math.exp(-Math.pow((e - .30 * R) / .035, 2)); h = -.13 * (1 - sm(0, .27, e)) + .06 * lip + pool * .02 * (1 - sm(.1, .5, g[0])); heat = cl(Math.max(pool * (1 - .55 * sm(.0, .26, e)), run * .6, (1 - sm(.26, .52, e)) * .34 * sm(.42, .62, fine + big * .3))); soot = burn(.28, .97, 1.15); dust = 0;
  } else { // a blast or a fire on the floor: rays of soot, burnt clean in the middle
    const ray = fb(cx * 9 + 9, sy * 9 + 9, z + 12, 4), reach = .42 + .62 * ray; soot = (1 - sm(reach * .45, reach, r)) * (.80 + .5 * fb(x * 7 + 9, y * 7 + 9, z + 3)) * (.84 + .16 * sm(.05, .32, r)); h = (fine - .5) * .02 * soot - .04 * (1 - sm(0, .4, r)); tone = .4; dust = bits * .4 * (1 - sm(.7, .9, r));
  }
  const end = 1 - sm(.86, .98, Math.max(Math.hypot(x, y), Math.max(Math.abs(x), Math.abs(y)))); return [cl(hole) * end, cl(bare) * end, cl(soot) * end, cl(dust) * end, tone, h * end, heat * end];
}
const shape = new Uint8Array(W * W * 4), relief = new Uint8Array(W * W * 4), kinds = 16;
for (let k = 0; k < kinds; k++) for (let v = 0; v < 4; v++) {
  const q = plan(k, v), id = k * 4 + v, X0 = id % N * C, Y0 = (id / N | 0) * C, G = C + 2, H = new Float32Array(G * G), V = new Array(G * G);
  // Each pixel is the mean of four points, or thin cracks break up.
  for (let j = 0; j < G; j++) for (let i = 0; i < G; i++) { const s = new Float64Array(7); for (let m = 0; m < 4; m++) { const p = at(k, q, ((i - 1 + (m & 1 ? .75 : .25)) / C) * 2 - 1, 1 - ((j - 1 + (m & 2 ? .75 : .25)) / C) * 2); for (let n = 0; n < 7; n++) s[n] += p[n] / 4; } V[j * G + i] = s; H[j * G + i] = s[5]; }
  for (let j = 0; j < C; j++) for (let i = 0; i < C; i++) {
    const o = ((Y0 + j) * W + X0 + i) * 4, g = (j + 1) * G + i + 1, s = V[g], nx = -(H[g + 1] - H[g - 1]) * C / 4, ny = -(H[g + G] - H[g - G]) * C / 4;
    // Slopes along U and V as they lie on the sheet: V runs down the picture.
    for (let n = 0; n < 4; n++) shape[o + n] = Math.round(s[n] * 255); relief[o] = Math.round((cl(nx * .5, -1, 1) * .5 + .5) * 255); relief[o + 1] = Math.round((cl(ny * .5, -1, 1) * .5 + .5) * 255); relief[o + 2] = Math.round(s[4] * 255); relief[o + 3] = Math.round(s[6] * 255);
  }
}
function tga(name, a) { const b = Buffer.alloc(18 + a.length); b[2] = 2; b.writeUInt16LE(W, 12); b.writeUInt16LE(W, 14); b[16] = 32; b[17] = 40; for (let i = 0; i < a.length; i += 4) { b[18 + i] = a[i + 2]; b[19 + i] = a[i + 1]; b[20 + i] = a[i]; b[21 + i] = a[i + 3]; } fs.writeFileSync(path.join(OUT, name + '.tga'), b); }
tga('T_MarkShape', shape); tga('T_MarkRelief', relief); console.log('MARKS', W, 'x', W);

if (process.argv[2]) { // the same sums as the material, on plain walls, lit from the upper left as by a torch
  const wall = [[.20, .075, .045], [.24, .225, .20], [.36, .33, .27], [.12, .17, .13], [.33, .34, .34], [.15, .09, .05], [.075, .055, .038], [.05, .038, .027], [.13, .12, .105], [.62, .68, .76], [.38, .50, .58], [.02, .026, .03], [.045, .045, .047], [.42, .42, .36], [.30, .28, .25], [.22, .21, .19]];
  const looks = JSON.parse(fs.readFileSync(path.join(__dirname, 'looks.json'), 'utf8')), S = 224, w = S * 8, h = S * 8, raw = Buffer.alloc((w * 3 + 1) * h), g = x => Math.round(255 * Math.pow(cl(x / (x * .6 + .5)), 1 / 2.2));
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const id = (y / S | 0) * 8 + (x / S | 0), k = id >> 2, u = Math.min(C - 1, x % S * C / S | 0), v = Math.min(C - 1, y % S * C / S | 0), o = (((id / N | 0) * C + v) * W + id % N * C + u) * 4, L = looks[k], s = i => shape[o + i] / 255, t = relief[o + 2] / 255, n = fb(x / 9, y / 9, k + 5) * .5 + fb(x / 60, y / 60, k) * .5;
    let c = [0, 0, 0], a = 0; const over = (q, m) => { for (let i = 0; i < 3; i++) c[i] = c[i] * (1 - m) + q[i] * m; a = a + m - a * m; }, so = cl(s(2) * L.soot); over(L.dust.map(z => z * (.55 + .9 * t)), s(3) * L.spread); over([.006, .0055, .005], so); over(L.bare.map(z => z * (.45 + 1.1 * t) * (1 - .45 * so)), s(1)); over([.004, .004, .004], s(0) * L.hole);
    const nx = (relief[o] / 255 - .5) * 4 * a, ny = (relief[o + 1] / 255 - .5) * 4 * a, l = Math.hypot(nx, ny, 1), d = cl((nx * -.5 + ny * -.55 + .67) / l), m = L.metal * s(1), sp = Math.pow(cl((nx * -.27 + ny * -.3 + .93) / l), m > .3 ? 26 : 9) * (m * .9 + .03);
    const heat = relief[o + 3] / 255 * (k === 14 && id % 4 < 2 ? 1 : 0), p = (y * (w * 3 + 1)) + 1 + x * 3; for (let i = 0; i < 3; i++) { const b = wall[k][i] * (.72 + .56 * n) * (1 - a) + c[i]; raw[p + i] = Math.min(255, g(b * (d * 1.5 + .08) * (1 - m * .5) + sp * mix(.4, 1, t) + heat * heat * [5, 1.3, .22][i] + Math.pow(heat, 6) * 3)); }
  }
  const tab = Array.from({ length: 256 }, (_, n) => { for (let q = 0; q < 8; q++) n = n & 1 ? 0xedb88320 ^ n >>> 1 : n >>> 1; return n >>> 0; }), crc = b => { let c = ~0; for (const v of b) c = tab[(c ^ v) & 255] ^ c >>> 8; return ~c >>> 0; }, chunk = (t, d) => { const b = Buffer.concat([Buffer.from(t), d]), l = Buffer.alloc(4), q = Buffer.alloc(4); l.writeUInt32BE(d.length); q.writeUInt32BE(crc(b)); return Buffer.concat([l, b, q]); }, head = Buffer.alloc(13); head.writeUInt32BE(w); head.writeUInt32BE(h, 4); head[8] = 8; head[9] = 2;
  fs.writeFileSync(process.argv[2], Buffer.concat([Buffer.from('\x89PNG\r\n\x1a\n', 'latin1'), chunk('IHDR', head), chunk('IDAT', zlib.deflateSync(raw)), chunk('IEND', Buffer.alloc(0))]));
}
