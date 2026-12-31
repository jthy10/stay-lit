"""Second half of the fire: looks at the voxels burn.py left, colours them and packs Content/Ward/Fire.bin. The game reads that file as it
is (Fire.inl), so nothing here is imported and no editor is needed: Content/Ward goes into the package with everything else in it.

    <blender>/4.5/python/bin/python.exe flames.py <work folder> [preview folder]

The file: "FIR2", how many clips, 12 floats for each (kind, x, y, w, h of the first picture as a share of the sheet, pictures in a row, pictures,
a second, width and height in cm, how high the flames reach, how much of the width burns), then two DXT5 sheets with their smaller copies,
zlib: the flames, and burnt ground for the decal M_MarkHot: its shape, and its relief with the glow of the embers in the alpha.
"""
import os, sys, zlib, struct
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); WORK = sys.argv[1]; SHOW = sys.argv[2] if len(sys.argv) > 2 else None
sys.path.append(os.path.join(os.path.dirname(os.path.dirname(sys.executable)), "lib", "site-packages"))
import openvdb
WARM, LOOP, OVER = 26, 48, 16 # as in burn.py
STRIP, WIDE, ISLANDS, TALL, LICK, FLAKE = range(6) # as in Fire.inl
# kind, folder, width of one picture, how coarsely the licks are cut out of it, which part of its width (a tongue or three of a strip, or all of it)
CLIPS = [(STRIP, "strip0", 160, 1.0, (.02, .40)), (STRIP, "strip0", 160, 1.0, (.31, .69)), (STRIP, "strip0", 160, 1.0, (.60, .98)), (STRIP, "strip1", 160, 1.0, (.02, .40)), (STRIP, "strip1", 160, 1.0, (.31, .69)), (STRIP, "strip1", 160, 1.0, (.60, .98)),
         (WIDE, "strip1", 320, 1.0, (0, 1)), (ISLANDS, "islands0", 256, 1.0, (0, 1)), (TALL, "tall0", 224, 1.35, (0, 1)), (LICK, "lick0", 128, .85, (0, 1)), (LICK, "lick1", 128, .85, (0, 1))]
SIDE = 4096

def ss(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def frame(folder, k):
    p = os.path.join(WORK, folder, "data", "fluid_data_%04d.vdb" % k)
    if not os.path.exists(p): return None
    box = openvdb.read(p, "shadow").evalActiveVoxelBoundingBox()[1]; F = np.zeros([n + 1 for n in box], np.float32); openvdb.read(p, "flame").copyToArray(F); return F
def look(F):
    """Straight through from the front: how much burning gas lies on each line, and how hot it is. Gas shines where it meets the air, so
    the middle of a flame is thinner than its skin."""
    burn = ss(.03, .30, F) * (1 - .80 * ss(.45, .92, F)) * .11; return np.stack([burn.sum(1), (burn * np.clip(.35 + .9 * F, 0, 1)).sum(1)], -1).transpose(1, 0, 2)[::-1]
def grow(a, h, w):
    """Cubic, so that the edges cut out of it afterwards are clean at any size."""
    for ax, n in ((0, h), (1, w)):
        m = a.shape[ax]; x = (np.arange(n) + .5) * m / n - .5; i = np.floor(x).astype(int); t = x - i; out = 0
        for k, c in ((-1, -.5 * t ** 3 + t ** 2 - .5 * t), (0, 1.5 * t ** 3 - 2.5 * t ** 2 + 1), (1, -1.5 * t ** 3 + 2 * t ** 2 + .5 * t), (2, .5 * t ** 3 - .5 * t ** 2)):
            s = [1] * a.ndim; s[ax] = n; out = out + np.take(a, np.clip(i + k, 0, m - 1), ax) * c.reshape(s)
        a = out
    return np.maximum(a, 0)
def tile(seed, cx, cy):
    """Smooth noise that repeats after cx and cy cells, so that what rises through it comes round again."""
    A = np.random.default_rng(seed).random((cy, cx)).astype(np.float32) * 2 * np.pi; gx, gy = np.cos(A), np.sin(A); e = lambda t: t * t * t * (t * (t * 6 - 15) + 10)
    def at(x, y):
        i, j = np.floor(x).astype(int), np.floor(y).astype(int); u, v = x - i, y - j; d = lambda p, q: gx[(j + q) % cy, (i + p) % cx] * (u - p) + gy[(j + q) % cy, (i + p) % cx] * (v - q); U, V = e(u), e(v)
        return np.clip(.5 + .78 * ((d(0, 0) * (1 - U) + d(1, 0) * U) * (1 - V) + (d(0, 1) * (1 - U) + d(1, 1) * U) * V), 0, 1)
    return at
RISE = [tile(1, 16, 24), tile(2, 32, 48), tile(3, 64, 96)]; SWAY = [tile(4, 8, 16), tile(5, 16, 32)]
def lick(two, k, cm):
    """The voxels are too coarse for the thin, torn upper half of a flame. It is cut out here by stretched noise that rises through it, the
    more so the higher up, and swings from side to side. One loop is a whole number of repeats. cm: across one point."""
    h, w = two.shape[:2]; t = k / LOOP; y = np.repeat((h - 1 - np.arange(h))[:, None] * cm, w, 1); x = np.repeat(np.arange(w)[None] * cm, h, 0); free = np.clip(y / 14, 0, 1) ** 1.2
    sx = (SWAY[0](x / 13, y / 16 - t * 16) - .5) * 9 * free + (SWAY[1](x / 6, y / 8 - t * 32) - .5) * 4.5 * free; sy = (SWAY[1](x / 7 + 9, y / 9 - t * 32) - .5) * 9 * free
    X = np.clip(np.arange(w)[None] + sx / cm, 0, w - 1.001); Y = np.clip(np.arange(h)[:, None] + sy / cm, 0, h - 1.001); i, j = X.astype(int), Y.astype(int); u, v = (X - i)[..., None], (Y - j)[..., None]
    p = (two[j, i] * (1 - u) + two[j, i + 1] * u) * (1 - v) + (two[j + 1, i] * (1 - u) + two[j + 1, i + 1] * u) * v
    n = .52 * RISE[0](x / 5.2 + sx * .05, y / 15 - t * 24) + .31 * RISE[1](x / 2.7, y / 7.5 - t * 48) + .17 * RISE[2](x / 1.3, y / 3.6 - t * 96)
    cut = ss(-.10, .26, n - .24 - .34 * np.clip(y / 42, 0, 1) ** .8 + .10 * np.clip(p[..., 0] - 1, 0, 1)); low = np.clip(y / 6, 0, 1); return p * (cut * low + (1 - low) * ss(.15, .6, n))[..., None]
STOPS = np.array([0, .22, .45, .66, .84, 1.0]); TONES = np.array([[.12, .012, .001], [.42, .052, .003], [.78, .135, .008], [1, .25, .020], [1, .37, .045], [1, .52, .11]])
def colour(two):
    """What is laid over the picture: colour, and how much of it. Bright where much hot gas lies behind itself, deep red and thin at the edges."""
    deep, heat = two[..., 0], two[..., 1] / np.maximum(two[..., 0], 1e-5); a = 1 - np.exp(-.80 * deep); t = np.clip(a * (.28 + .80 * heat) - .03, 0, 1)
    c = np.stack([np.interp(t, STOPS, TONES[:, k]) for k in range(3)], -1); cover = np.clip(ss(.015, .60, a) * (.42 + .50 * a), 0, 1); return np.concatenate([c, cover[..., None]], -1)
HEM = [tile(6, 5, 3), tile(7, 13, 6), tile(8, 29, 9)]
def hem(c, t, lift):
    """The foot of a flame that stands on the ground in a wide line: it begins at another height in every column, fades to nothing there and burns
    darker, so that no straight edge is left where the picture ends. The heights wander, and are back where they began after one loop."""
    h, w = c.shape[:2]; x, y = (np.arange(w) + .5) / w, ((h - np.arange(h) - .5) / h)[:, None]; n = .50 * HEM[0](x * 5, t * 3 + 0 * x) + .32 * HEM[1](x * 13, t * 6 + 0 * x) + .18 * HEM[2](x * 29, t * 9 + 0 * x)
    foot = (lift * ss(.34, .68, n) + lift * 1.3 * (ss(.24, 0, x) + ss(.24, 0, 1 - x)))[None]; up = ss(0, 1, (y - foot - .008) / (.045 + .45 * lift)); c[..., 3] *= up; c[..., :3] *= (.30 + .70 * ss(0, .26, y - foot))[..., None] ** np.array([.6, 1, 1.2]); return c
VOXELS = {}
def clip(folder, wide, fine, part, foot=.05, lift=0):
    if folder not in VOXELS: VOXELS[folder] = [frame(folder, WARM + 1 + k) for k in range(LOOP + OVER)]; VOXELS[folder] = [look(F) for F in VOXELS[folder] if F is not None]
    raw = list(VOXELS[folder])
    if len(raw) < 6: return None
    over = OVER if len(raw) == LOOP + OVER else max(1, len(raw) // 4); n = len(raw) - over
    for k in range(over): w = (k + .5) / over; raw[k] = raw[n + k] * (1 - w) + raw[k] * w # the end runs into the beginning
    raw = np.stack(raw[:n]); vox = float(openvdb.read(os.path.join(WORK, folder, "data", "fluid_data_%04d.vdb" % (WARM + 1)), "flame").transform.voxelSize()[0]) * 100; lit = raw[..., 0] > .12; tops = np.array([(np.nonzero(f.any(1))[0][0] if f.any() else f.shape[0] - 1) for f in lit]); H, W = raw.shape[1:3]
    top = max(0, int(tops.min()) - 5); cols = np.nonzero(lit.any((0, 1)))[0]; left, right = max(0, cols[0] - 5), min(W, cols[-1] + 6); left, right = int(left + (right - left) * part[0]), int(left + (right - left) * part[1]); raw = raw[:, top:, left:right].copy(); h, w = raw.shape[1:3]
    if part != (0, 1): # less and less gas towards the sides, so that it burns out there and is not cut off
        x = (np.arange(w) + .5) / w; raw *= ((ss(-.02, .34, x) * ss(-.02, .34, 1 - x)) ** 1.5)[None, None, :, None]
    lit = raw[..., 0] > .12; first = np.array([np.nonzero(f.any(1))[0][0] if f.any() else h - 1 for f in lit]); top = max(0, int(np.percentile(first, 12)) - 4); raw, lit = raw[:, top:], lit[:, top:]; h = raw.shape[1] # room for all but the highest few licks
    high = np.array([(h - np.nonzero(f.any(1))[0][0]) / h if f.any() else 0 for f in lit]); burns = lit[:, -max(3, h // 12):].any(1).mean()
    tall = int(np.ceil(wide * h / w / 16) * 16); out = []
    for k, f in enumerate(raw):
        c = colour(lick(grow(f, tall, wide), k * LOOP / n, vox * w / wide / fine)); y, x = (np.arange(tall) + .5) / tall, (np.arange(wide) + .5) / wide
        c[..., 3] *= (ss(0, .05, x) * ss(0, .05, 1 - x))[None] * (ss(0, .06, y) * ((.25 if foot < .1 else 0) + (.75 if foot < .1 else 1) * ss(0, foot, 1 - y)))[:, None]; c = hem(c, k / n, lift) if lift else c; c[:1, :, 3] = c[:, :1, 3] = c[:, -1:, 3] = 0; out.append(c)
    print(folder, "%d pictures of %dx%d, box %dx%d voxels, reach %.2f, burning width %.2f" % (n, wide, tall, w, h, np.percentile(high, 60), burns), flush=True)
    return np.stack(out), w * vox, h * vox, float(np.percentile(high, 60)) * .92, float(np.clip(burns, .4, .95))
def flake():
    y, x = np.mgrid[0:32, 0:32] / 15.5 - 1; r = np.sqrt((x * 1.05) ** 2 + (y * 1.05) ** 2); c = np.zeros((32, 32, 4)); c[..., :3] = [1, .40, .07]; c[..., :3] += ss(.55, 0, r)[..., None] * np.array([0, .25, .16]); c[..., 3] = ss(1, .45, r); return c
def srgb(x): return np.where(x <= .0031308, x * 12.92, 1.055 * np.maximum(x, 1e-9) ** (1 / 2.4) - .055)

# ---- DXT5
def pack(img):
    """img 0-255, alpha last. The colours of each block lie along one line, and it is the solid parts that count."""
    h, w = img.shape[:2]; b = img.reshape(h // 4, 4, w // 4, 4, 4).transpose(0, 2, 1, 3, 4).reshape(-1, 16, 4).astype(np.float32); out = np.zeros((len(b), 16), np.uint8); part = 1 << 17
    for s in range(0, len(b), part):
        q = b[s:s + part]; a = np.rint(q[..., 3]); hi, lo = a.max(1), a.min(1); bits = np.zeros(len(q), np.uint64)
        k = np.rint((hi[:, None] - a) / np.maximum(hi - lo, 1)[:, None] * 7).astype(np.uint64); code = np.where(k == 0, 0, np.where(k == 7, 1, k + 1)).astype(np.uint64); code[hi == lo] = 0
        for i in range(16): bits |= code[:, i] << np.uint64(3 * i)
        o = out[s:s + part]; o[:, 0], o[:, 1] = hi, lo; o[:, 2:8] = bits.view(np.uint8).reshape(-1, 8)[:, :6]
        c = q[..., :3]; W = (q[..., 3:] + 2) / 257; m = (c * W).sum(1) / W.sum(1); d = c - m[:, None]; C = np.einsum("nik,nil->nkl", d * W, d); v = np.ones((len(q), 3), np.float32)
        for _ in range(6): v = np.einsum("nkl,nl->nk", C, v); v /= np.maximum(np.linalg.norm(v, axis=1, keepdims=True), 1e-6)
        t = np.einsum("nik,nk->ni", d, v); t = np.where(q[..., 3] > 3, t, 0); A, B = m + t.max(1)[:, None] * v, m + t.min(1)[:, None] * v
        to = lambda x: ((np.rint(np.clip(x[:, 0], 0, 255) * 31 / 255).astype(np.uint32) << 11) | (np.rint(np.clip(x[:, 1], 0, 255) * 63 / 255).astype(np.uint32) << 5) | np.rint(np.clip(x[:, 2], 0, 255) * 31 / 255).astype(np.uint32))
        back = lambda x: np.stack([(x >> 11) * 255 / 31, (x >> 5 & 63) * 255 / 63, (x & 31) * 255 / 31], -1).astype(np.float32)
        p, r = to(A), to(B); p, r = np.maximum(p, r), np.minimum(p, r); P, R = back(p), back(r); four = np.stack([P, R, (2 * P + R) / 3, (P + 2 * R) / 3], 1); near = ((c[:, :, None] - four[:, None]) ** 2).sum(-1).argmin(-1).astype(np.uint32); near[p == r] = 0
        ix = np.zeros(len(q), np.uint32)
        for i in range(16): ix |= near[:, i] << np.uint32(2 * i)
        o[:, 8:10] = p.astype(np.uint16).view(np.uint8).reshape(-1, 2); o[:, 10:12] = r.astype(np.uint16).view(np.uint8).reshape(-1, 2); o[:, 12:16] = ix.view(np.uint8).reshape(-1, 4)
    return out.tobytes()
def sheet(img, mips, light):
    """The smaller copies are averaged by how much each point covers, so no dark rims creep in."""
    raw = b""; size = img.shape[0]
    for k in range(mips):
        x = img.copy(); x[..., :3] = srgb(np.clip(x[..., :3], 0, 1)) if light else x[..., :3]; raw += pack(np.clip(x, 0, 1) * 255)
        if k + 1 < mips:
            w = img[..., 3:] + (1e-4 if light else 1); s = img[..., :3] * w; f = lambda q: (q[::2, ::2] + q[1::2, ::2] + q[::2, 1::2] + q[1::2, 1::2]) / 4; img = np.concatenate([f(s) / f(w), f(img[..., 3:])], -1).astype(np.float32)
    z = zlib.compress(raw, 9); print("sheet %d, %d copies, %.1f MB in memory, %.1f MB in the file" % (size, mips, len(raw) / 1e6, len(z) / 1e6), flush=True); return struct.pack("<4i", size, size, mips, len(z)) + z

# ---- the embers in the scorch
def noise(n, cells, seed):
    g = np.random.default_rng(seed).random((cells + 1, cells + 1)); x = np.linspace(0, cells, n, endpoint=False); i = x.astype(int); t = x - i; t = t * t * (3 - 2 * t); a = g[i][:, i] * (1 - t) + g[i][:, i + 1] * t; b = g[i + 1][:, i] * (1 - t) + g[i + 1][:, i + 1] * t; return a * (1 - t[:, None]) + b * t[:, None]
def ground():
    """Burnt ground, four kinds, in the last four cells of the sheets M_MarkHot reads: what is black, and what glows in it. Fuel runs out
    in lobes and tongues, so the edge is ragged, with a few spots that burnt on their own."""
    side = 2048; n = side // 8; shape, r = np.zeros((side, side, 4), np.float32), np.zeros((side, side, 4), np.float32); shape[..., 3] = 1; r[..., :3] = [128 / 255, 128 / 255, .40]; y, x = np.mgrid[0:n, 0:n] / (n - 1) * 2 - 1
    for k in range(4):
        N = [noise(n, c, 100 * k + c) for c in (4, 9, 21, 48, 110)]; d = np.hypot(x + (N[0] - .5) * .5, y + (noise(n, 4, 100 * k + 7) - .5) * .5); f = .70 - d + (N[1] - .5) * .34 + (N[2] - .5) * .20 + (N[3] - .5) * .10
        spots = ss(.80, .90, N[2] * .6 + N[1] * .4 + .12 * (N[3] - .5)) * ss(.98, .80, np.hypot(x, y)); black = np.clip(np.maximum(ss(-.03, .20, f) * (.70 + .24 * N[2] + .16 * (N[4] - .5)), spots * .6), 0, .97) * ss(.99, .86, np.hypot(x, y))
        crack = 1 - np.abs(N[2] * .55 + N[3] * .45 - .5) * 2; soft = ss(.30, .72, N[3] * .5 + N[4] * .5); vein = ss(.80, 1, crack) * ss(.36, .66, N[1]) * (.35 + .65 * soft); edge = ss(-.03, .05, f) * (1 - ss(.05, .20, f)) * ss(.42, .70, N[2]) * (.3 + .7 * soft); coal = ss(.46, .80, N[2] * .5 + N[1] * .5) * soft
        at = (slice(7 * n, 8 * n), slice((4 + k) * n, (5 + k) * n)); shape[at + (2,)] = black; r[at + (3,)] = np.clip(np.maximum(np.maximum(edge * .75, vein * .36), coal * .58) * ss(.10, .55, black), 0, 1) * .72
    return shape, r

if __name__ == "__main__":
    page = np.zeros((SIDE, SIDE, 4), np.float32); page[..., :3] = [.42, .058, .004]; y = 0; heads = []; stand_in = None
    for kind, folder, wide, fine, part in CLIPS:
        got = clip(folder, wide, fine, part, .24 if kind == LICK else .05, {TALL: .19, WIDE: .20, STRIP: .17, ISLANDS: .14}.get(kind, 0)) # what clings to a body has no floor to stand on, so its foot is soft
        if got is None: got = stand_in; print(folder, "is not there, another stands in for it", flush=True)
        stand_in = stand_in or got; pics, vw, vh, reach, burns = got; n, h, w = pics.shape[:3]; row = SIDE // w; need = (n + row - 1) // row
        if y + need * h > SIDE - 32: raise SystemExit("the sheet is full")
        for k in range(n): Y, X = y + k // row * h, k % row * w; page[Y:Y + h, X:X + w] = pics[k]
        heads.append((kind, 0, y / SIDE, w / SIDE, h / SIDE, row, n, 30, vw, vh, reach, burns)); y += need * h
    page[SIDE - 32:, :32] = flake(); heads.append((FLAKE, 0, (SIDE - 32) / SIDE, 32 / SIDE, 32 / SIDE, 1, 1, 30, 1, 1, 1, 1)); print("%d of %d rows used" % (y, SIDE), flush=True)
    to = os.path.join(HERE, "..", "..", "Content", "Ward", "Fire.bin"); data = b"FIR3" + struct.pack("<i", len(heads)) + b"".join(struct.pack("<12f", *q) for q in heads) + sheet(page, 6, True) + b"".join(sheet(q, 6, False) for q in ground())
    open(to, "wb").write(data); print("Fire.bin %.1f MB" % (len(data) / 1e6))
    if SHOW:
        sys.path.insert(0, SHOW); from img import save
        def film(x): x = x * 1.6; return np.clip((x * (2.51 * x + .03)) / (x * (2.43 * x + .59) + .14), 0, 1) ** (1 / 2.2) * 255
        save(os.path.join(SHOW, "sheet.png"), film(page[::2, ::2, :3] * page[::2, ::2, 3:] * 5.5 + .012 * (1 - page[::2, ::2, 3:]))); q = [x[-256:, 1024:] for x in ground()]; save(os.path.join(SHOW, "coal.png"), film(.25 * (1 - q[0][..., 2:3]) + q[1][..., 3:] ** 2 * np.array([5, 1.3, .22]) * 4 * .55))
