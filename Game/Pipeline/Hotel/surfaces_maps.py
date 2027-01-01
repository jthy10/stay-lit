"""Textures of the hotel's surfaces: scans packed into one map each, and patterns drawn here.
    python -I surfaces_maps.py <folder of the raw scans> <output folder> <ffmpeg.exe> [names]
Every map is linear: R and G slope (128 is flat), B tone (128 is the average, so a tint keeps its brightness), A roughness or height.
Raw scans: see SOURCES.md. Blender's own python has the numpy this needs."""
import os, subprocess, sys
import numpy as np
RAW, OUT, FF = sys.argv[1:4]; ONLY = sys.argv[4].split(",") if len(sys.argv) > 4 else None
os.makedirs(OUT, exist_ok=True)

def read(path, size, grey=False):
    d = subprocess.run([FF, "-v", "error", "-i", os.path.join(RAW, path), "-vf", "scale=%d:%d:flags=area" % (size, size), "-f", "rawvideo", "-pix_fmt", "gray" if grey else "rgb24", "-"], stdin=subprocess.DEVNULL, capture_output=True, check=True).stdout
    a = np.frombuffer(d, np.uint8).astype(np.float32) / 255
    return a.reshape(size, size) if grey else a.reshape(size, size, 3)
def tga(name, rgba):
    h, w = rgba.shape[:2]; b = (np.clip(rgba, 0, 1) * 255 + .5).astype(np.uint8)[..., [2, 1, 0, 3]]
    with open(os.path.join(OUT, name + ".tga"), "wb") as f: f.write(bytes([0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, w & 255, w >> 8, h & 255, h >> 8, 32, 0x28]) + b.tobytes())
    print(name, w, h, [round(float(x), 3) for x in rgba.reshape(-1, 4).mean(0)], flush=True)
def blur(a, s): # wraps around, like the maps do
    n, m = a.shape; y = np.fft.fftfreq(n)[:, None]; x = np.fft.rfftfreq(m)[None]
    return np.fft.irfft2(np.fft.rfft2(a) * np.exp(-2 * (np.pi * s) ** 2 * (x * x + y * y)), s=a.shape).astype(np.float32)
def tone(rgb, flat, gain):
    """Brightness against its own surroundings: large patches go, since the shader has its own."""
    l = (rgb ** 2.2) @ np.array([.3, .59, .11], np.float32); big = blur(l, flat) if flat else l.mean(); t = l / np.maximum(big, .02); return .5 * (1 + (t / t.mean() - 1) * gain)
def slope(h, k): return .5 - (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * k, .5 - (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * k
def pack(name, rg, b, a): tga(name, np.dstack([rg[..., 0], rg[..., 1], b, a]))
def even(a): # every value equally common, so a threshold of .8 always means a fifth of the area
    r = np.empty(a.size, np.float32); r[np.argsort(a, axis=None)] = np.linspace(0, 1, a.size, dtype=np.float32); return r.reshape(a.shape)
def cloud(n, low, fall, seed, squeeze=(1, 1), high=1e9):
    r = np.random.default_rng(seed).standard_normal((n, n)).astype(np.float32); y = np.fft.fftfreq(n)[:, None] * n * squeeze[1]; x = np.fft.rfftfreq(n)[None] * n * squeeze[0]
    f = np.sqrt(x * x + y * y); g = np.where((f >= low) & (f < high), np.maximum(f, 1e-3) ** -fall, 0); return np.fft.irfft2(np.fft.rfft2(r) * g, s=(n, n)).astype(np.float32)

def pile():      # cut pile, 60 cm
    p = "Carpet012/Carpet012_2K-JPG_"; pack("T_Pile", read(p + "NormalDX.jpg", 1024), tone(read(p + "Color.jpg", 1024), 30, .8), read(p + "AmbientOcclusion.jpg", 1024, True))
def stone():     # veined marble, 180 cm. Polished, so no slope: R clouds, G roughness, B tone, A veins
    p = "Marble012/Marble012_2K-JPG_"; t = tone(read(p + "Color.jpg", 2048), 0, .9)
    tga("T_Stone", np.dstack([even(cloud(2048, 3, 1.7, 41)), read(p + "Roughness.jpg", 2048, True), t, np.clip(blur(1 - t * 2, 1.2) * 2.2, 0, 1)]))
def walnut():    # veneer, grain along U, 120 cm
    p = "walnut_veneer_02/walnut_veneer_02_"; pack("T_Walnut", read(p + "nor_dx.jpg", 2048), tone(read(p + "diff.jpg", 2048), 0, .8), read(p + "rough.jpg", 2048, True))
def brushed():   # brushed sheet, 60 cm; A holds wiping marks and finger marks
    n = 1024; p = "Metal009/Metal009_2K-JPG_"; m = np.abs(cloud(n, 3, 1.5, 8, (1, .5))); m = 1 - np.minimum(m / m.std(), 1); r = np.random.default_rng(5); y, x = np.mgrid[0:n, 0:n].astype(np.float32); prints = np.zeros((n, n), np.float32)
    for i in range(46):
        cx, cy, a, s = r.uniform(0, n), r.uniform(0, n), r.uniform(-.7, .7), r.uniform(11, 15); dx = (x - cx + n / 2) % n - n / 2; dy = (y - cy + n / 2) % n - n / 2; u, v = dx * np.cos(a) + dy * np.sin(a), -dx * np.sin(a) + dy * np.cos(a)
        q = np.hypot(u / s, v / (s * 1.4)); ridge = .5 + .5 * np.sin(np.hypot(u, v * .8 - s * .5) * 2.1 + np.sin(v * .2) * 1.5); prints = np.maximum(prints, np.clip((1 - q) * 4, 0, 1) * (.35 + .65 * ridge) * r.uniform(.3, 1))
    pack("T_Brushed", read(p + "NormalDX.jpg", n), tone(read(p + "Color.jpg", n), 60, 1.6), np.clip(.45 * even(cloud(n, 2, 1.4, 9, (.35, 1))) + .25 * m + .6 * prints, 0, 1))
def glaze():     # hand-glazed clay, 100 cm
    p = "GlazedTerracotta001/GlazedTerracotta001_2K-JPG_"; pack("T_Glaze", read(p + "NormalDX.jpg", 1024), tone(read(p + "Color.jpg", 1024), 90, .9), read(p + "Roughness.jpg", 1024, True))
def plaster():   # painted plaster with hairlines, 200 cm; A is where the cracks are
    p = "PaintedPlaster017/PaintedPlaster017_2K-JPG_"; t = tone(read(p + "Color.jpg", 2048), 0, 1.4); l = blur(t, .8); pack("T_Plaster", read(p + "NormalDX.jpg", 2048), t, np.clip((blur(t, 9) - l) * 9 - .25, 0, 1))
def fibre():     # mineral fibre board: worm holes and pin holes, 60 cm
    n = 1024; a = cloud(n, 38, .2, 21, (.42, 1), 120); worm = np.clip((a / a.std() - 1.75) * 2.2, 0, 1); b = cloud(n, 130, 0, 22, (1, 1), 250); pin = np.clip((b / b.std() - 2.35) * 2.5, 0, 1); hole = blur(np.maximum(worm, pin * .8), .7); grain = cloud(n, 60, .6, 23); grain /= grain.std()
    x, y = slope(-hole * 3 + grain * .10, .10); tga("T_Fibre", np.dstack([x, y, .5 * (1 - hole * .78 + grain * .035), 1 - hole]))

# ---- weather for everything: R large patches, G small ones, B runs (long in V), A shoe prints and scuffs (300 cm across)
def wear():
    n = 1024; r = np.random.default_rng(77); y, x = np.mgrid[0:n, 0:n].astype(np.float32); marks = np.zeros((n, n), np.float32); cm = n / 300; grit = even(cloud(n, 20, .9, 14)); lost = even(cloud(n, 5, 1.2, 15))
    for i in range(17): # someone walks across: left and right soles
        cx, cy, a = r.uniform(0, 300), r.uniform(0, 300), r.uniform(0, 6.283); weight = r.uniform(.35, 1)
        for step in range(3):
            side = 1 if step % 2 else -1; px = (cx + np.cos(a) * step * 62 - np.sin(a) * side * 9) * cm; py = (cy + np.sin(a) * step * 62 + np.cos(a) * side * 9) * cm; b = a + side * .12
            dx = (x - px + n / 2) % n - n / 2; dy = (y - py + n / 2) % n - n / 2; u, v = (dx * np.cos(b) + dy * np.sin(b)) / cm, (-dx * np.sin(b) + dy * np.cos(b)) / cm * side
            wide = np.interp(u, [-14.2, -13, -10, -4, 0, 5, 9, 12, 14.2], [0, 2.4, 3.4, 2.7, 3.2, 4.8, 4.7, 3.4, 0]); ball = np.clip((wide - np.abs(v)) * 2.2, 0, 1)
            arch = np.clip(np.abs(u + 4) - 1.6, 0, 1); tread = np.clip(np.sin(u * 5.2 + np.abs(v) * 1.1) * 1.6 + .9, 0, 1); marks = np.maximum(marks, ball * arch * tread * weight * np.clip(lost * 1.8 - .25, 0, 1) * (.45 + .55 * grit))
    for i in range(60): # black heel marks and drag lines
        cx, cy, a, c, l = r.uniform(0, n), r.uniform(0, n), r.uniform(0, 6.283), r.uniform(-.004, .004), r.uniform(12, 90); dx = (x - cx + n / 2) % n - n / 2; dy = (y - cy + n / 2) % n - n / 2; u, v = dx * np.cos(a) + dy * np.sin(a), -dx * np.sin(a) + dy * np.cos(a)
        marks = np.maximum(marks, np.clip(1.3 - np.abs(v - c * u * u), 0, 1) * np.clip((l - np.abs(u)) / 14, 0, 1) * r.uniform(.2, .75) * (.3 + .7 * grit))
    tga("T_Wear", np.dstack([even(cloud(n, 2, 2.15, 11)), even(cloud(n, 10, 1.35, 12)), even(cloud(n, 3, 1.55, 13, (1, 14))), marks]))

# ---- drawn patterns: R carpet figure, G carpet gold line, B paper figure, A paper fine lines
def pattern():
    n, k = 1024, 2; N = n * k; y, x = np.mgrid[0:N, 0:N].astype(np.float32) / N
    # Fans in staggered rows, each row covering the foot of the one behind it. The map is 90 cm: two fans across, four rows up.
    fig = np.zeros((N, N), np.float32); gold = np.zeros((N, N), np.float32); done = np.zeros((N, N), bool); U, V = x * 2, y * 4; aa = 4 / N
    s = lambda e: np.clip(e / (aa * 1.4) + .5, 0, 1)
    for row in range(5, -2, -1): # row 5 stands at the foot of the picture and lies on top
        u = (U - .5 * (row % 2)) % 1 - .5; v = row + 1 - V; r = np.hypot(u, v * .5); a = np.arctan2(u, v * .5); inside = (r < .5) & (v > -1e-6) & ~done
        n2 = 9; t = (a / np.pi + .5) * n2; f = np.abs(t - np.floor(t) - .5) # 0 in the middle of a ray, .5 between two
        rim = s(.0085 - np.abs(r - .4885)); ring = s(.0045 - np.abs(r - .445)); hub = s(.0045 - np.abs(r - .135)); blade = s((.5 - f - .15) * np.pi / n2 * r) * s(r - .165) * s(.415 - r - .055 * (f * 2) ** 2); inner = s(.105 - r)
        dots = s(.0135 - np.hypot(r - .467, (((a / np.pi + .5) * 22) % 1 - .5) * np.pi / 22 * .467)); stem = s(.0028 - (.5 - f) * np.pi / n2 * r) * s(r - .15) * s(.44 - r)
        F = np.maximum(np.maximum(blade * .92, inner), dots * .7); G = np.maximum(np.maximum(rim, ring), np.maximum(hub, stem * .8)); fig[inside] = F[inside]; gold[inside] = G[inside]; done |= inside
    # Paper: an ogee trellis with a stylised palmette over fine lines, 1.6 times as tall as wide, half drop.
    paper = np.zeros((N, N), np.float32); fine = np.zeros((N, N), np.float32); q = lambda e: np.clip(e * N / 2.2 + .5, 0, 1)
    for ox, oy in ((0, 0), (.5, .5)):
        u = np.abs((x - ox + .5) % 1 - .5); v = ((y - oy + .5) % 1 - .5) * 1.6 # v runs down
        width = .25 + .235 * np.cos(v / 1.6 * 2 * np.pi); trellis = np.abs(u - width); w = .010 + .010 * np.cos(v / 1.6 * 4 * np.pi) ** 2; paper = np.maximum(paper, q(w - trellis * .9)); fine = np.maximum(fine, q(.0022 - np.abs(trellis - .036)))
        # a frozen fountain, the figure of the years around 1930: jets rise from a stem and fall over in arcs that end in drops
        for i, (rad, top) in enumerate(((.034, -.235), (.058, -.165), (.082, -.085), (.104, .005), (.122, .105))):
            d2 = np.hypot(u - rad, v - top); thick = .0105 * (1 - .45 * np.clip(u / (2 * rad), 0, 1)); arc = q(thick - np.abs(d2 - rad)) * (v < top); fall = q(thick * .62 - np.abs(u - 2 * rad)) * (v >= top) * (v < top + .045 + .012 * i); paper = np.maximum(paper, np.maximum(arc, fall)); paper = np.maximum(paper, q(.0095 - np.hypot(u - 2 * rad, (v - top - .068 - .012 * i) * .75)))
        paper = np.maximum(paper, q(.0085 + .02 * np.clip(v + .3, 0, .6) ** 2 - u) * (v > -.235) * (v < .30)); paper = np.maximum(paper, q(.020 - np.hypot(u, (v + .30) * .55))); paper = np.maximum(paper, q(.075 - u - np.abs(v - .30) * 3.2)); paper = np.maximum(paper, q(.0045 - np.abs(v - .335)) * (u < .05))
    fine = np.maximum(fine, .55 * (.5 + .5 * np.cos(x * 2 * np.pi * 40)) ** 3)
    half = lambda a: a.reshape(n, k, n, k).mean((1, 3)); tga("T_Pattern", np.dstack([half(fig), half(gold), half(paper), half(fine)]))

for f in (pile, stone, walnut, brushed, glaze, plaster, fibre, wear, pattern):
    if not ONLY or f.__name__ in ONLY: f()
