"""Shapes of sixteen holes for the decal M_Hole (looks.py): T_Hole.tga, four by four. Cells 0-7 plaster, 8-11 a board shot through, 12-15 torn cloth.
Only the shape is in the sheet; the laths, the stuffing and the dark behind them are drawn by the material at their true size and depth.
    python holes.py <output folder>
R how much of the wall is still there (1 whole, .5 the lip of the hole, 0 gone), G how pale and crumbly, B grain, A how much of the old surface is covered."""
import os, sys, struct
import numpy as np
OUT, N = sys.argv[1], 512; os.makedirs(OUT, exist_ok=True)
def ss(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def noise(seed, f, g=None):
    """Smooth noise that repeats at the cell's edge."""
    g = g or f; r = np.random.default_rng(seed).random((g, f)); x = np.arange(N) / N * f; y = np.arange(N) / N * g; i, j = x.astype(int), y.astype(int); u, v = x - i, y - j; u, v = u * u * (3 - 2 * u), (v * v * (3 - 2 * v))[:, None]
    a = r[j % g][:, i % f] * (1 - u) + r[j % g][:, (i + 1) % f] * u; b = r[(j + 1) % g][:, i % f] * (1 - u) + r[(j + 1) % g][:, (i + 1) % f] * u; return a * (1 - v) + b * v
def fbm(seed, f, n=4, g=None): return sum(noise(seed + k * 7, f << k, (g << k) if g else None) * .5 ** k for k in range(n)) / sum(.5 ** k for k in range(n)) * 2 - 1
Y, X = np.mgrid[0:N, 0:N]; X, Y = (X + .5) / N * 2 - 1, (Y + .5) / N * 2 - 1; RAD, ANG = np.hypot(X, Y), np.arctan2(Y, X)
def ring(rng, ks, amp): return sum(amp / k ** .8 * np.sin(ANG * k + rng.uniform(0, 7)) for k in ks)
def facets(rng, n, amp): # plaster breaks along straight edges
    a = np.sort(rng.uniform(-np.pi, np.pi, n)); r = 1 + rng.uniform(-amp, amp, n); return np.interp(ANG, np.concatenate([a - 2 * np.pi, a, a + 2 * np.pi]), np.tile(r, 3))
sheet = np.zeros((4 * N, 4 * N, 4))
for c in range(16):
    rng = np.random.default_rng(100 + c); f1, f2, f3 = fbm(c * 31 + 1, 5), fbm(c * 31 + 2, 14), fbm(c * 31 + 3, 40, 3)
    if c < 8:
        R = .43 * facets(rng, rng.integers(9, 14), .26) + ring(rng, (2, 3), .025) + .05 * f1 + .022 * f2; d = RAD - R; lip = .11 * (1 + .9 * f1) + .05; wall = .5 + .5 * ss(0, lip, d) - .5 * ss(0, .035, -d)
        skin = R * 1.0 + lip * (1.0 + .5 * facets(rng, 11, .7)) + .02 * f3; cover = ss(.012, -.012, RAD - skin)
        for k in range(rng.integers(4, 8)): # cracks run on into the paint
            a = rng.uniform(-np.pi, np.pi); L = rng.uniform(.62, .96); w = np.angle(np.exp(1j * (ANG - a - .20 * f1 * RAD - .06 * f2))) * RAD; cover = np.maximum(cover, ss(.007, .002, np.abs(w)) * ss(L, L - .25, RAD) * (RAD > .3) * .75)
        grit = (.62 + .30 * f2 + .22 * f3) * ss(.004, -.004, RAD - skin); grain = .5 + .5 * f3
    elif c < 12: # the grain runs along V
        lon = .42 * facets(rng, 15, .30); R = np.hypot(.55 * np.cos(ANG), 1.0 * np.sin(ANG)) * .43 + .10 * np.abs(np.sin(ANG)) ** 5 * fbm(c * 31 + 5, 22, 2, 2) + .018 * f2; d = RAD - R; wall = .5 + .5 * ss(0, .13 + .10 * np.abs(np.sin(ANG)), d) - .5 * ss(0, .03, -d)
        streak = fbm(c * 31 + 6, 46, 3, 3); skin = R + .05 + .20 * np.abs(np.sin(ANG)) ** 3 * (.6 + .9 * fbm(c * 31 + 7, 26, 2, 2)); cover = ss(.02, -.02, RAD - skin); grit = .55 + .45 * streak; grain = .5 + .5 * streak
    else:
        flaps = facets(rng, 7, .5); R = .34 * flaps + .03 * f1 + .012 * f3; d = RAD - R; wall = .5 + .5 * ss(0, .09, d) - .5 * ss(0, .05, -d); cover = ss(.015, -.01, RAD - R - .06 - .03 * f1); fray = np.sin(ANG * rng.integers(60, 90) + 6 * f1); cover = np.maximum(cover, ss(.2, .9, fray) * ss(.10, .0, RAD - R - .05) * .8); grit = .5 + .5 * f2; grain = .5 + .5 * f3
    cover *= ss(1.0, .93, np.maximum(np.abs(X), np.abs(Y))); y, x = c // 4 * N, c % 4 * N; sheet[y:y + N, x:x + N] = np.stack([wall, np.clip(grit, 0, 1), np.clip(grain, 0, 1), cover], -1)
b = (np.clip(sheet, 0, 1) * 255 + .5).astype(np.uint8)
with open(os.path.join(OUT, "T_Hole.tga"), "wb") as f: f.write(struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, 4 * N, 4 * N, 32, 0x28)); f.write(b[..., [2, 1, 0, 3]].tobytes())
# ---- the material of looks.py once more, in numpy, to judge it without the editor
if len(sys.argv) > 2:
    def tap(cell, u, v): i = np.clip((u * N).astype(int), 0, N - 1); j = np.clip((v * N).astype(int), 0, N - 1); return sheet[cell // 4 * N + j, cell % 4 * N + i]
    def shade(cell, u, v, side, deep, view):
        kind = 0 if cell < 8 else 1 if cell < 12 else 2; th = (1.7, 1.2, .9)[kind]; su, sv = -view[0] / max(view[2], .25) / side, -view[1] / max(view[2], .25) / side; t0 = tap(cell, u, v); done = np.zeros(u.shape, bool); col = np.zeros(u.shape + (3,))
        rim = np.array([(.60, .56, .48), (.46, .31, .17), (.24, .22, .19)][kind]); light = np.array([-.5, .35, .8]); light = light / np.linalg.norm(light)
        for k in range(6):
            d = th * k / 5; t = tap(cell, u + su * d, v + sv * d); at = np.where(t[..., 0] >= .5, (1 - t[..., 0]) * 2 * th, 99); hit = (d >= at - th * .1) & ~done; e = 3 / N; gu = tap(cell, u + su * d + e, v + sv * d)[..., 0] - tap(cell, u + su * d - e, v + sv * d)[..., 0]; gv = tap(cell, u + su * d, v + sv * d + e)[..., 0] - tap(cell, u + su * d, v + sv * d - e)[..., 0]
            n = np.stack([-gu * 6, -gv * 6, np.ones_like(gu)], -1); n /= np.linalg.norm(n, axis=-1, keepdims=True); col[hit] = (rim * t[..., 1:2] * (1 - .5 * d / th) * (.25 + .9 * np.clip((n * light).sum(-1), 0, 1))[..., None])[hit]; done |= hit
        p, q = u + su * th, v + sv * th; cm = (p - .5) * side; row = np.floor(cm / 4.3); a = cm / 4.3 - row; g = tap(cell, np.mod(p * side / 30, 1) * .9 + .05, np.mod(q * side / 90 + row * .37, 1) * .9 + .05)[..., 2]
        if kind == 0: far = np.hypot(p - .5, q - .5) * side + 2.5 * np.sin(row * 7.3) + 3 * (g - .5); lath = (a < .79) & ~((far < side * .155) & (side > 34)); c = np.where(lath[..., None], np.array([.27, .18, .10]) * (.55 + .8 * g[..., None]) * (1 - .55 * ss(.62, .79, a) - .3 * ss(.1, 0, a))[..., None] * .5, .008)
        elif kind == 1: c = np.full(u.shape + (3,), .006)
        else: c = np.array([.50, .40, .22]) * (.35 + .7 * tap(cell, p * .7 + .1, q * .7 + .1)[..., 2:3]) * .45
        col = np.where(done[..., None], col, c); return col, t0[..., 3:]
    S = 380; tiles = []
    for cell, side, look in ((0, 26, 0), (3, 26, .8), (5, 60, .5), (2, 110, -.7), (8, 14, 0), (10, 14, .7), (12, 14, .4), (14, 14, 0)):
        v, u = np.mgrid[0:S, 0:S] / S; view = np.array([.2, look, 1.]); view /= np.linalg.norm(view); wall = np.array([.30, .33, .27]) if cell < 8 else np.array([.16, .09, .045]) if cell < 12 else np.array([.20, .045, .04]); c, a = shade(cell, u, v, side, 4, view); c = wall * .8 * (1 - a) + c * a; tiles.append(np.rot90(c)) # the grain lies level
    im = np.concatenate([np.concatenate(tiles[:4], 1), np.concatenate(tiles[4:], 1)], 0); im = (np.clip(im * 1.6, 0, 1) ** (1 / 2.2) * 255).astype(np.uint8); open(sys.argv[2], "wb").write(b"P6 %d %d 255\n" % (im.shape[1], im.shape[0]) + im.tobytes())
