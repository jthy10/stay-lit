"""Second half of the explosion: lights the voxels blast.py left, looks at them from the side and packs Content/Ward/Blast.bin. The game reads
that file as it is (BlastFX.inl); only the material M_Blast (blastlook.py) has to be made in the editor.

    <blender>/4.5/python/bin/python.exe ball.py <work folder> shade <clip> [part parts]     voxels to pictures, <work>/<clip>.npy
    <blender>/4.5/python/bin/python.exe ball.py <work folder> pack [preview folder]         pictures to Blast.bin

Every picture has four numbers a point: how much light the fire sends through what is before it (square root, 1 is MOST), how much light from above
reaches the soot there, how much from the left, and how much of what is behind is covered. The colour of the fire follows from its strength.
The file: "BLS1", how many clips, 8 floats for each (kind 0 open 1 low, width and height in cm, how far below the drum's foot the picture starts,
pictures, in a row, MOST, 0) and 64 times in seconds, then one DXT5 sheet with its smaller copies for each, zlib.
"""
import os, sys, struct
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); WORK, WHAT = sys.argv[1], sys.argv[2]
sys.path.append(HERE); sys.path.append(os.path.join(os.path.dirname(os.path.dirname(sys.executable)), "lib", "site-packages"))
import openvdb
from flames import pack, ss
CLIPS = [("open0", 0), ("open1", 0), ("low0", 1)]
CELL, COUNT, ACROSS, MOST = 512, 64, 8, 36.
# which pictures of the simulation are kept: every one while the ball grows, fewer once only smoke moves
KEEP = list(range(1, 34)) + [int(round(34 + (84 - 34) * k / 30)) for k in range(31)]

def grids(folder, k):
    p = os.path.join(WORK, folder, "data", "fluid_data_%04d.vdb" % k); names = [g.name for g in openvdb.readAllGridMetadata(p)]; meta = {}; box = None
    for n in ("shadow", "density"):
        if n in names: box = openvdb.read(p, "shadow" if "shadow" in names else "density").evalActiveVoxelBoundingBox()[1]; break
    out = {}
    for n in ("density", "flame", "temperature", "heat"):
        if n in names: g = openvdb.read(p, n); a = np.zeros([b + 1 for b in box], np.float32); g.copyToArray(a); out[n] = a; meta["vox"] = float(g.transform.voxelSize()[0])
    out["temperature"] = out.get("temperature", out.get("heat")); return out, meta["vox"]
def wave(seed, n=48):
    """Smooth noise that repeats after n cells, as a block to look things up in."""
    a = np.random.default_rng(seed).random((n, n, n)).astype(np.float32); return a
def look(block, x, y, z):
    n = block.shape[0]; out = 0
    i, j, k = np.floor(x).astype(np.int32), np.floor(y).astype(np.int32), np.floor(z).astype(np.int32); u, v, w = (x - i).astype(np.float32), (y - j).astype(np.float32), (z - k).astype(np.float32); u, v, w = (t * t * (3 - 2 * t) for t in (u, v, w))
    i %= n; j %= n; k %= n; I, J, K = (i + 1) % n, (j + 1) % n, (k + 1) % n
    a = block[i, j, k] * (1 - w) + block[i, j, K] * w; b = block[i, J, k] * (1 - w) + block[i, J, K] * w; c = block[I, j, k] * (1 - w) + block[I, j, K] * w; d = block[I, J, k] * (1 - w) + block[I, J, K] * w
    return (a * (1 - v) + b * v) * (1 - u) + (c * (1 - v) + d * v) * u
def finer(a, n):
    """Along x and z only; the way through the ball needs no more points."""
    for ax in (0, 2):
        m = a.shape[ax]; x = (np.arange(m * n) + .5) / n - .5; i = np.floor(x).astype(int); t = (x - i).astype(np.float32); s = [1, 1, 1]; s[ax] = m * n; t = t.reshape(s)
        a = np.take(a, np.clip(i, 0, m - 1), ax) * (1 - t) + np.take(a, np.clip(i + 1, 0, m - 1), ax) * t
    return a
def soft(a, r):
    """A quick blur: three running means along each axis."""
    for ax in range(3):
        for _ in range(2):
            p = [(0, 0)] * 3; p[ax] = (r + 1, r); c = np.cumsum(np.pad(a, p, mode="edge"), ax, dtype=np.float32); n = a.shape[ax]; a = (np.take(c, range(2 * r + 1, n + 2 * r + 1), ax) - np.take(c, range(0, n), ax)) / (2 * r + 1)
    return a
BLOCKS = [wave(s) for s in (3, 5, 8, 13)]
def picture(folder, k, state):
    g, vox = grids(folder, k); D, F, T = (np.maximum(g[n], 0) for n in ("density", "flame", "temperature")); all_ = D + F * 2; total = all_.sum() + 1e-6
    ax = [np.arange(n) * vox for n in D.shape]; mid = [float((all_.sum(tuple(j for j in range(3) if j != i)) * ax[i]).sum() / total) for i in range(3)]; wide = np.sqrt(sum(float((all_.sum(tuple(j for j in range(3) if j != i)) * (ax[i] - mid[i]) ** 2).sum() / total) for i in range(3)) / 3) + .15
    N = 2; D, F, T = finer(D / state["thick"], N), finer(F, N), finer(T, N); v = vox / N; nx, ny, nz = D.shape
    # The solver's own detail ends at its voxels. Finer curls are cut out of the edges by noise that moves and grows with the ball.
    X = ((np.arange(nx) * v - mid[0]) / wide)[:, None, None].astype(np.float32); Y = ((np.arange(ny) * vox - mid[1]) / wide)[None, :, None].astype(np.float32); Z = ((np.arange(nz) * v - mid[2]) / wide)[None, None, :].astype(np.float32); turn = k * .012
    n = np.zeros(D.shape, np.float32)
    for i, (f, w) in enumerate(((2.3, .34), (5.2, .34), (11, .20), (23, .12))): n += w * look(BLOCKS[i], np.broadcast_to(X * f + 24 + turn * f * .3, D.shape), np.broadcast_to(Y * f + 24, D.shape), np.broadcast_to(Z * f + 24 - turn * f, D.shape))
    n = (n - .5) * 2.7; edge = lambda a, w: a * ss(0, 1, a / w - .35 + n * .85); D = edge(D, .34); F = edge(F, .30)
    heat = np.clip(T / state["hot"], 0, 1); young = max(0, 1 - (k - 1) / 7) # at the first moment all of it glows white
    burn = F / (F + .25); glow = burn * (5 * heat ** 3 + 46 * heat ** 8 * (.22 + .78 * young) + .35 * heat) * (.35 + 1.3 * ss(-.5, .7, n)) * 1.7 + D * .4 * heat ** 4
    soot = D * (2.6 + 2.4 * ss(.2, -.6, n)); thick = soot + burn * 1.5; glow = glow.astype(np.float32)
    lit = soft(glow[::2 * N, ::2, ::2 * N], 3); lit = np.repeat(np.repeat(np.repeat(lit, 2 * N, 0), 2, 1), 2 * N, 2)[:nx, :ny, :nz]; lit = np.pad(lit, [(0, a - b) for a, b in zip((nx, ny, nz), lit.shape)], mode="edge"); shine = glow + soot * lit * .055
    over = np.exp(-.55 * (np.cumsum(thick[:, :, ::-1], 2)[:, :, ::-1] - thick) * v); left = np.exp(-.55 * (np.cumsum(thick, 0) - thick) * v)
    before = np.exp(-(np.cumsum(thick, 1) - thick * .5) * vox); part = (1 - np.exp(-thick * vox)) * before
    E = (shine * before * vox).sum(1); A = 1 - np.exp(-thick.sum(1) * vox); P = part * soot / np.maximum(thick, 1e-5); s = P.sum(1) + 1e-4; U, L = (P * over).sum(1) / s, (P * left).sum(1) / s
    # clear at the rim of the box, so that no straight edge shows
    x, z = (np.arange(nx) + .5) / nx, (np.arange(nz) + .5) / nz; rim = (ss(0, .06, x) * ss(0, .06, 1 - x))[:, None] * (1 if folder.startswith("low") else ss(0, .07, 1 - z)[None]) * ss(-.012, .03, z)[None]
    return np.stack([E * rim, U, L, A * rim], -1).transpose(1, 0, 2)[::-1], nx * v, nz * v
def fit(a, h, w):
    """To the size of a cell: averaged down or drawn up, whichever it takes."""
    for ax, n in ((0, h), (1, w)):
        m = a.shape[ax]; x = (np.arange(n) + .5) * m / n - .5; i = np.floor(x).astype(int); t = x - i; out = 0
        for q, c in ((-1, -.5 * t ** 3 + t ** 2 - .5 * t), (0, 1.5 * t ** 3 - 2.5 * t ** 2 + 1), (1, -1.5 * t ** 3 + 2 * t ** 2 + .5 * t), (2, .5 * t ** 3 - .5 * t ** 2)): s = [1, 1, 1]; s[ax] = n; out = out + np.take(a, np.clip(i + q, 0, m - 1), ax) * c.reshape(s)
        a = out
    return np.maximum(a, 0)
def shade(name, part=0, parts=1):
    hot = 0; thick = max(float(np.percentile(d[d > .01], 96)) for d in (grids(name, k)[0]["density"] for k in (12, 24)))
    for k in (4, 8, 12): g, _ = grids(name, k); t = g["temperature"][g["flame"] > .1]; hot = max(hot, float(np.percentile(t, 97)) if t.size else 0)
    print(name, "hottest %.2f" % hot, {n: float(a.max()) for n, a in g.items()}, flush=True); high = CELL // 2 if name.startswith("low") else CELL
    for q in range(part, COUNT, parts):
        to = os.path.join(WORK, "%s_%02d.npz" % (name, q))
        P, w, h = picture(name, KEEP[q], {"hot": hot or 1, "thick": thick}); P = fit(P, high, CELL); np.savez(to, P=P.astype(np.float32), w=w, h=h); print(name, q, "E %.1f cover %.2f" % (P[..., 0].max(), P[..., 3].mean()), flush=True)

BLACK = np.array([[0, 0, 0], [.10, .006, .0005], [.55, .075, .004], [1, .28, .03], [1, .55, .16], [1, .82, .50], [1, .95, .85]]); AT = np.array([0, .10, .28, .50, .70, .88, 1.0])
def colour(e):
    """The same steps as M_Blast: from a dull red through orange to nearly white. e is the square root of the share of MOST."""
    return np.stack([np.interp(e, AT, BLACK[:, k]) for k in range(3)], -1) * (e ** 2 * MOST)[..., None]
def film(x): x = x * .8; return np.clip((x * (2.51 * x + .03)) / (x * (2.43 * x + .59) + .14), 0, 1) ** (1 / 2.2) * 255
def load(name): z = [np.load(os.path.join(WORK, "%s_%02d.npz" % (name, q))) for q in range(COUNT)]; return np.stack([f["P"] for f in z]), float(z[0]["w"]), float(z[0]["h"])
if __name__ == "__main__":
    if WHAT == "shade": shade(sys.argv[3], *(int(v) for v in sys.argv[4:6]))
    else:
        import zlib
        heads, sheets = [], []
        for name, kind in CLIPS:
            if not os.path.exists(os.path.join(WORK, "%s_00.npz" % name)): print(name, "is not there"); continue
            P, w, h = load(name); hh = P.shape[1]; rows = COUNT // ACROSS; page = np.zeros((rows * hh, ACROSS * CELL, 4), np.float32); page[..., 1:3] = .5
            for q in range(COUNT): Y, X = q // ACROSS * hh, q % ACROSS * CELL; page[Y:Y + hh, X:X + CELL] = np.stack([np.sqrt(np.clip(P[q, ..., 0] / MOST, 0, 1)), np.clip(P[q, ..., 1], 0, 1), np.clip(P[q, ..., 2], 0, 1), np.clip(P[q, ..., 3], 0, 1)], -1)
            heads.append(struct.pack("<8f", kind, w * 100, h * 100, 0, COUNT, ACROSS, MOST, 0) + struct.pack("<64f", *[(k - 1) / 30 for k in KEEP]))
            raw, img, size = b"", page, page.shape
            for k in range(6): raw += pack(np.clip(img, 0, 1) * 255); img = (img[::2, ::2] + img[1::2, ::2] + img[::2, 1::2] + img[1::2, 1::2]) / 4
            z = zlib.compress(raw, 9); sheets.append(struct.pack("<4i", size[1], size[0], 6, len(z)) + z); print(name, "%.1f m by %.1f, %.1f MB" % (w, h, len(z) / 1e6), flush=True)
            if len(sys.argv) > 3:
                pick = [0, 1, 2, 3, 5, 7, 10, 14, 18, 23, 29, 37, 45, 54, 63]; back = .02; rowsout = []
                for r in range(3): rowsout.append(np.concatenate([film(colour(np.sqrt(np.clip(P[q, ..., 0] / MOST, 0, 1))) + P[q, ..., 3:] * .035 * (.25 + .5 * P[q, ..., 1:2] + .25 * P[q, ..., 2:3]) * .8 + (1 - P[q, ..., 3:]) * back) for q in pick[r * 5:r * 5 + 5]], 1))
                out = np.clip(np.concatenate(rowsout, 0), 0, 255).astype(np.uint8)
                with open(os.path.join(sys.argv[3], name + ".ppm"), "wb") as f: f.write(b"P6 %d %d 255\n" % (out.shape[1], out.shape[0])); f.write(out.tobytes())
        to = os.path.join(HERE, "..", "..", "Content", "Ward", "Blast.bin") if len(sys.argv) < 5 else sys.argv[4]
        open(to + ".new", "wb").write(b"BLS1" + struct.pack("<i", len(heads)) + b"".join(heads) + b"".join(sheets)); os.replace(to + ".new", to); print("Blast.bin %.1f MB" % (os.path.getsize(to) / 1e6))
