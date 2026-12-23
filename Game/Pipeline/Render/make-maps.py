"""Derive the night HDRI and the missing normal / occlusion-roughness-metal maps.

Run with Blender, which supplies numpy and the image reader:
    blender -b --factory-startup --python make-maps.py -- <folder with cz0.jpg cz1.jpg long0.jpg>
The gun JPEGs are embedded in Pipeline/Field/cz.glb and long.glb. Everything else is in the repo.
Masks hold R = cavity occlusion, G = roughness, B = metalness. Normals use the DirectX green channel.
"""
import os, struct, sys, time, zlib
import numpy as np
import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
OUT, ROOT = os.path.join(HERE, "Maps"), os.path.join(HERE, "..", "..")
GUNS = sys.argv[sys.argv.index("--") + 1]

def load(path, size=None):
    image = bpy.data.images.load(os.path.abspath(path))
    image.colorspace_settings.name = "Non-Color"
    if size:
        image.scale(*size)
    w, h = image.size
    data = np.empty(w * h * image.channels, np.float32)
    image.pixels.foreach_get(data)
    data = data.reshape(h, w, image.channels)[::-1, :, :3].copy()
    bpy.data.images.remove(image)
    return data

def png(name, data):
    h, w = data.shape[:2]
    data = (np.clip(data, 0, 1) * 255 + .5).astype(np.uint8)
    raw = b"".join(b"\0" + row.tobytes() for row in data)
    def chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body))
    path = os.path.join(OUT, name + ".png")
    for attempt in range(8):  # another program may briefly hold the old file open
        try:
            f = open(path, "wb"); break
        except OSError:
            if attempt == 7: raise
            time.sleep(1)
    with f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))

def blur(a, r):
    """Three box passes, edge clamped: close to a Gaussian of the same radius."""
    r = max(1, int(r))
    for _ in range(3):
        for axis in (0, 1):
            pad = [(0, 0)] * a.ndim; pad[axis] = (r + 1, r)
            c = np.cumsum(np.pad(a, pad, mode="edge"), axis=axis, dtype=np.float64)
            n = a.shape[axis]
            a = ((np.take(c, range(2 * r + 1, 2 * r + 1 + n), axis) - np.take(c, range(0, n), axis)) / (2 * r + 1)).astype(np.float32)
    return a

def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)

def grey(a): return a @ np.array([.3, .59, .11], np.float32)
def saturation(a): return (a.max(-1) - a.min(-1)) / (a.max(-1) + .02)

def height(g, fine, broad, sigma):
    """Photo brightness to relief: remove large lighting, keep several scales of detail."""
    h = (g - blur(g, broad)) * .55 + (g - blur(g, broad / 4)) * .45
    h = blur(h, fine) if fine else h
    return np.clip(h / (h.std() * sigma + 1e-5), -1, 1)

def normal(h, strength):
    dx = np.gradient(h, axis=1) * strength
    dy = np.gradient(h, axis=0) * strength
    n = np.sqrt(dx * dx + dy * dy + 1)
    return np.stack([-dx / n * .5 + .5, -dy / n * .5 + .5, 1 / n * .5 + .5], -1)

def surface(c, strength, rough, metal, fine=2, broad=40):
    """Returns normal and mask. rough(g, s, h) and metal(g, s, c) shape the response."""
    g, s = grey(c), saturation(c)
    h = height(g, fine, broad, 3)
    ao = np.clip(1 - .9 * np.maximum(0, blur(h, 6) - h), .35, 1)
    return normal(h, strength), np.stack([ao, np.clip(rough(g, s, h), .06, 1), np.clip(metal(g, s, c), 0, 1)], -1)

NONE = lambda g, s, c: g * 0
def rusty(c):  # orange-brown areas: oxide is rough and is not a metal
    return smooth(.08, .22, c[..., 0] - c[..., 2])
# Each atlas is a 2 x 2 sheet: top left, top right, bottom left, bottom right.
CONCRETE = dict(strength=2.6, rough=lambda g, s, h: .86 - .10 * h - .12 * smooth(.25, .5, s), metal=NONE)
BRICK = dict(strength=3.2, rough=lambda g, s, h: .84 - .10 * h, metal=NONE)
SHEETS = {
    "patina": (os.path.join(ROOT, "Pipeline/Ultra/patina.png"), [
        dict(strength=.9, rough=lambda g, s, h: .40 - .16 * smooth(.2, .7, g) + .22 * smooth(.25, .45, s), metal=lambda g, s, c: 1 - .8 * smooth(.30, .50, s) * (c[..., 0] > c[..., 2])),
        dict(strength=2.2, rough=lambda g, s, h: .52 + .10 * h, metal=lambda g, s, c: .85 * smooth(.24, .12, s) * smooth(.38, .24, g)),
        dict(strength=2.4, rough=lambda g, s, h: .84 - .10 * h, metal=NONE), CONCRETE]),
    "district": (os.path.join(ROOT, "Art/district.png"), [CONCRETE, BRICK,
        dict(strength=2.4, rough=lambda g, s, h: .82 - .12 * h, metal=NONE),
        dict(strength=2.0, rough=lambda g, s, h: .48 + .08 * h, metal=NONE)]),
    "street": (os.path.join(ROOT, "Pipeline/Ultra/street.png"), [dict(strength=2.4, rough=lambda g, s, h: .74 - .30 * smooth(.14, .06, g), metal=NONE)] * 4),
    # Skin has an oily sheen where it is smooth and pale. Blood stays wet. Cloth is matte.
    "patient": (os.path.join(ROOT, "Pipeline/Ultra/patient.png"), [
        dict(strength=2.2, fine=1, broad=24, rough=lambda g, s, h: .60 - .12 * smooth(.35, .65, g) - .10 * smooth(.45, .7, s), metal=NONE)] * 2 + [
        dict(strength=2.2, rough=lambda g, s, h: .86 - .08 * h, metal=NONE)] * 2),
}
os.makedirs(OUT, exist_ok=True)
for name, (path, parts) in SHEETS.items():
    sheet = load(path, (2048, 2048)); size = sheet.shape[0]; half = size // 2
    N, M = np.zeros_like(sheet), np.zeros_like(sheet)
    for i, part in enumerate(parts):
        # Work on each quarter alone so relief never bleeds across a border.
        y, x = slice(half * (i // 2), half * (i // 2 + 1)), slice(half * (i % 2), half * (i % 2 + 1))
        n, m = surface(sheet[y, x], **part)
        if name == "patina" and i == 1 or name == "district" and i == 3:
            oxide = rusty(sheet[y, x]); m[..., 1] = m[..., 1] * (1 - oxide) + .92 * oxide; m[..., 2] *= 1 - oxide
        N[y, x], M[y, x] = n, m
    png("T_{}_N".format(name), N); png("T_{}_M".format(name), M)
    print("MAPS", name, sheet.shape, M.reshape(-1, 3).mean(0))
    # One quarter of a sheet cannot repeat. Large surfaces get their own wrapping tile instead.
    if name in ("patina", "district"):
        T = 1024; crop = sheet[half:, half:][:T, :T]
        for axis in (0, 1):  # fade in a copy shifted by half, which is continuous over the border
            k = smooth(150, 20, np.minimum(np.arange(T), T - 1 - np.arange(T)).astype(np.float32))
            k = k[:, None, None] if axis == 0 else k[None, :, None]
            crop = crop * (1 - k) + np.roll(crop, T // 2, axis) * k
        oxide = rusty(crop)[..., None]
        if name == "patina":
            tile_name, part = "concrete", parts[3]
        else:  # neutral paint, so the vertex colour decides the hue; rust keeps its own
            tile_name, part = "painted", parts[3]
            g = grey(crop)[..., None]; g = np.clip(.70 + (g - g.mean()) * .8, 0, 1)
            crop = g * (1 - oxide) + np.clip(crop * 1.15, 0, 1) * oxide
        n, m = surface(crop, **part)
        if tile_name == "painted":
            m[..., 1:2] = m[..., 1:2] * (1 - oxide) + .92 * oxide
        png("T_{}_C".format(tile_name), crop); png("T_{}_N".format(tile_name), n); png("T_{}_M".format(tile_name), m)
        print("TILE", tile_name)

# Guns. Polymer frame, coated steel slide, and a rifle that mixes both.
wear = lambda g, s, c: smooth(.34, .55, g) * smooth(.30, .14, s)
for name, file, part in (
    ("Polymer", "cz0.jpg", dict(strength=1.5, rough=lambda g, s, h: .66 - .16 * smooth(.12, .5, g) + .08 * h, metal=NONE)),
    ("Slide", "cz1.jpg", dict(strength=1.0, rough=lambda g, s, h: .46 - .18 * smooth(.2, .6, g) + .06 * h, metal=lambda g, s, c: 1 - .6 * smooth(.35, .6, s))),
    ("Carbine", "long0.jpg", dict(strength=1.3, rough=lambda g, s, h: .60 - .20 * smooth(.2, .6, g) + .06 * h, metal=wear))):
    c = load(os.path.join(GUNS, file), (2048, 2048))
    n, m = surface(c, fine=1, broad=16, **part)
    png("T_{}_N".format(name), n); png("T_{}_M".format(name), m)
    print("MAPS", name, m.reshape(-1, 3).mean(0))

# Tileable detail for parts that only carry a flat colour: light orange-peel paint with scuffs.
S = 512; rng = np.random.default_rng(1601)
def tile(sigma):
    f = np.fft.fftfreq(S) * S
    k = np.exp(-(f[:, None] ** 2 + f[None] ** 2) * (2 * np.pi * sigma / S) ** 2 / 2)
    a = np.fft.ifft2(np.fft.fft2(rng.standard_normal((S, S))) * k).real
    return a / a.std()
h = .55 * tile(2.2) + .35 * tile(7) + .5 * np.minimum(0, tile(1.1) + 2.2)
dx, dy = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * .16, (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * .16
n = np.sqrt(dx * dx + dy * dy + 1)
png("T_detail_N", np.stack([-dx / n * .5 + .5, -dy / n * .5 + .5, 1 / n * .5 + .5], -1))
smudge = tile(22) * .5 + tile(5) * .3
png("T_detail_M", np.stack([np.clip(1 + .12 * np.minimum(h, 0), .5, 1), np.clip(.5 + .13 * smudge, .1, .9), np.clip(.5 + .2 * tile(12), 0, 1)], -1))

# Night HDRI: the game's own panorama, expanded from display range to scene luminance.
W, H = 2048, 1024
sky = load(os.path.join(ROOT, "Art/ridge.png"), (W, H))
# The painting shows extra crescent moons beside the one behind the cloud. Remove them.
soft = blur(sky, 14); Y, X = np.mgrid[0:H, 0:W]
for x, y, r in ((508, 247, 26), (470, 300, 24), (388, 308, 22)):
    d = np.hypot(X - x * W / 1774, Y - y * H / 887) / (r * W / 1774)
    k = smooth(1, .55, d)[..., None]; sky = sky * (1 - k) + soft * k
# Cross-fade a mirrored copy over the join so the panorama wraps.
edge = 200; k = (.5 * smooth(edge, 0, np.minimum(np.arange(W), W - 1 - np.arange(W))))[None, :, None]
sky = sky * (1 - k) + sky[:, ::-1] * k
lin = np.where(sky <= .04045, sky / 12.92, ((sky + .055) / 1.055) ** 2.4)
lum = lin @ np.array([.2126, .7152, .0722])
peak = smooth(.12, .75, lum) * (Y < H * .5)
lin = lin * (1 + 22 * peak ** 1.6)[..., None]
moon = np.array([400 * W / 1774, 318 * H / 887])
d = np.hypot((X - moon[0]) * 1.0, Y - moon[1])
glow = 10 * np.exp(-(d / 13) ** 2) + 1.1 * np.exp(-d / 34) + .10 * np.exp(-d / 150)
lin = (lin + glow[..., None] * np.array([.74, .86, 1.0])).astype(np.float32)
top = lin.max(-1); exponent = np.where(top > 1e-9, np.floor(np.log2(np.maximum(top, 1e-9))) + 1, 0)
rgbe = np.zeros((H, W, 4), np.uint8)
rgbe[..., :3] = np.clip(lin / 2.0 ** exponent[..., None] * 256, 0, 255); rgbe[..., 3] = np.where(top > 1e-9, exponent + 128, 0)
with open(os.path.join(OUT, "T_night.hdr"), "wb") as f:
    f.write(b"#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y %d +X %d\n" % (H, W))
    for row in rgbe:  # new-style scanlines, stored as literal runs
        f.write(bytes((2, 2, W >> 8, W & 255)))
        for c in range(4):
            line = row[:, c].tobytes()
            for i in range(0, W, 128):
                f.write(bytes((len(line[i:i + 128]),)) + line[i:i + 128])
weight = np.cos((Y + .5) / H * np.pi - np.pi / 2)
print("HDRI peak {:.1f} mean {}".format(lin.max(), (lin * weight[..., None]).sum((0, 1)) / weight.sum()), "moon u {:.4f} v {:.4f}".format(moon[0] / W, moon[1] / H))
print("MAPS COMPLETE")
