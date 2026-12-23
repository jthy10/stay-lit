"""Author the original tileable Blackridge town surfaces (colour, normal, AO/rough/metal).

Run with any Python that has numpy, for example Blender's bundled interpreter:
    python -I make-textures.py
Everything here is generated from noise and layout rules; no scans or third-party art.
"""
import os, struct, zlib
import numpy as np

N = 1024
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "Textures")
rng = np.random.default_rng(6061)
Y, X = np.mgrid[0:N, 0:N].astype(np.float64)

def noise(cells, seed):
    """Tileable smooth value noise in 0..1."""
    g = np.random.default_rng(seed).random((cells, cells))
    u, v = X / N * cells, Y / N * cells
    i, j = u.astype(int) % cells, v.astype(int) % cells
    fu, fv = u % 1, v % 1
    fu, fv = fu * fu * (3 - 2 * fu), fv * fv * (3 - 2 * fv)
    a, b = g[j, i], g[j, (i + 1) % cells]
    c, d = g[(j + 1) % cells, i], g[(j + 1) % cells, (i + 1) % cells]
    return (a * (1 - fu) + b * fu) * (1 - fv) + (c * (1 - fu) + d * fu) * fv

def fbm(cells, seed, octaves=5):
    total, amp, norm = 0, 1.0, 0
    for k in range(octaves):
        total = total + amp * noise(cells * 2 ** k, seed + k)
        norm += amp; amp *= .55
    return total / norm

def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)

def png(name, data):
    data = (np.clip(data, 0, 1) * 255 + .5).astype(np.uint8)
    raw = b"".join(b"\0" + row.tobytes() for row in data)
    def chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body))
    with open(os.path.join(OUT, name + ".png"), "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", N, N, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))

def save(name, colour, height, rough, depth, metal=0.0):
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * depth
    dy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * depth
    length = np.sqrt(dx * dx + dy * dy + 1)
    png(name + "_N", np.stack([-dx / length * .5 + .5, -dy / length * .5 + .5, 1 / length * .5 + .5], -1))
    blur = height
    for s in (2, 4, 8):
        blur = (blur + np.roll(blur, s, 0) + np.roll(blur, -s, 0) + np.roll(blur, s, 1) + np.roll(blur, -s, 1)) / 5
    ao = np.clip(1 - 1.7 * np.maximum(0, blur - height), .25, 1)
    png(name + "_C", colour)
    png(name + "_M", np.stack([ao, np.clip(rough, .04, 1), np.full_like(ao, metal)], -1))
    print(name)

def rgb(*c): return np.array(c, float)
def tint(base, value): return base[None, None, :] * value[..., None]

def bricks(rows, cols, mortar, seed, stagger=.5, jitter=0.0):
    r = Y / N * rows
    row = r.astype(int)
    c = X / N * cols + (row % 2) * stagger
    col = np.floor(c).astype(int) % cols
    ids = np.random.default_rng(seed).random((rows, cols, 3))[row % rows, col]
    fx = np.minimum(c % 1, 1 - c % 1) * N / cols
    fy = np.minimum(r % 1, 1 - r % 1) * N / rows
    wob = (fbm(32, seed + 9, 3) - .5) * mortar * 1.6
    edge = np.minimum(fx, fy) + wob - ids[..., 2] * jitter
    return ids, smooth(mortar * .5, mortar * 1.5, edge), r % 1

os.makedirs(OUT, exist_ok=True)
grain, broad, stain = fbm(64, 1, 4), fbm(4, 20, 5), fbm(6, 40, 6)
def streak(across, down, seed):
    g = np.random.default_rng(seed).random((down, across))
    u, v = X / N * across, Y / N * down
    i, j, fu, fv = u.astype(int) % across, v.astype(int) % down, u % 1, v % 1
    fu, fv = fu * fu * (3 - 2 * fu), fv * fv * (3 - 2 * fv)
    return ((g[j, i] * (1 - fu) + g[j, (i + 1) % across] * fu) * (1 - fv)
            + (g[(j + 1) % down, i] * (1 - fu) + g[(j + 1) % down, (i + 1) % across] * fu) * fv)

drip = streak(70, 3, 60) * .45 + streak(170, 5, 61) * .2 + fbm(4, 62, 4) * .35

# Brick: soft fired colour spread, a few burnt headers, chipped arrises and lime bloom.
ids, face, _ = bricks(16, 8, 5, 101)
chip = smooth(.62, .74, fbm(24, 111, 4))
tone = .62 + .38 * ids[..., 0] - .32 * (ids[..., 1] > .88)
clay = tint(rgb(.70, .45, .37), tone * (.78 + .44 * grain))
lime = tint(rgb(.62, .59, .54), .72 + .4 * grain)
c = clay * face[..., None] + lime * (1 - face[..., None])
c = c * (1 - .42 * smooth(.45, .75, stain))[..., None] + .10 * (smooth(.62, .8, broad) * face)[..., None]
h = face * (.72 + .16 * ids[..., 2]) - .28 * chip * face + .10 * grain
save("Brick", c, h, .93 - .18 * face * ids[..., 0] - .14 * smooth(.5, .8, stain), 3.4)

# Clapboard: lapped boards with peeling paint down to grey timber.
r = Y / N * 12; board = r.astype(int); f = r % 1
shift = np.random.default_rng(7).random(12)[board]
fibre = np.repeat(np.random.default_rng(8).random((N, 64)), N // 64, 1) * .5 + streak(9, 341, 90) * .5
peel = smooth(.52, .60, fbm(10, 131, 6) * .72 + .28 * (1 - f) + .10 * (shift - .5))
joint = smooth(0, 5, np.abs((X / N + shift) % 1 - .5) * N)
paint = tint(rgb(.86, .85, .80), .84 + .16 * grain + .10 * (shift - .5))
wood = tint(rgb(.40, .36, .31), .60 + .75 * fibre)
c = paint * (1 - peel)[..., None] + wood * peel[..., None]
c *= (.42 + .58 * smooth(0, .07, f))[..., None] * (1 - .38 * smooth(.42, .8, drip))[..., None] * (.55 + .45 * joint)[..., None]
h = (1 - f) * .0 + f * .55 * 1.0 - .10 * peel + .05 * fibre * peel - .5 * (1 - smooth(0, .05, f)) - .22 * (1 - joint)
save("Siding", c, h, .60 + .34 * peel + .05 * grain, 3.0)

# Slate shingles in staggered courses.
ids, face, f = bricks(14, 10, 3, 201, .5, 2.5)
lip = smooth(0, .10, f)
c = tint(rgb(.56, .57, .60), (.55 + .55 * ids[..., 0]) * (.75 + .4 * grain))
moss = smooth(.60, .74, fbm(7, 221, 5))
c = c * (1 - .65 * moss)[..., None] + tint(rgb(.30, .36, .20), .5 + grain) * (.65 * moss)[..., None]
c *= (.35 + .65 * face * lip)[..., None]
save("Shingle", c, face * (.35 + .5 * f + .15 * ids[..., 1]) + .06 * grain, .66 + .25 * moss + .08 * ids[..., 2], 3.2)

# Plaster: trowelled lime render, hairline cracks and spalled patches.
warp = fbm(5, 301, 4)
crack = np.abs(fbm(5, 311, 6) - .5)
cracks = 1 - smooth(.002, .010, crack)
cracks *= smooth(.48, .58, warp)
spall = smooth(.66, .69, fbm(5, 331, 6))
c = tint(rgb(.86, .83, .76), .80 + .22 * fbm(24, 341, 4))
c = c * (1 - spall)[..., None] + tint(rgb(.56, .46, .38), .65 + .5 * grain) * spall[..., None]
c *= (1 - .48 * smooth(.42, .82, drip))[..., None] * (1 - .55 * cracks)[..., None]
h = .6 + .10 * fbm(30, 351, 4) - .35 * spall - .3 * cracks + .12 * spall * grain
save("Plaster", c, h, .88 + .08 * spall, 3.0)

# Cobbles: worn, domed setts with damp sand in the joints.
rows, cols = 16, 16
r = Y / N * rows; row = r.astype(int)
o = np.random.default_rng(401).random(rows)
cc = X / N * cols + o[row % rows]
ids = np.random.default_rng(402).random((rows, cols, 3))[row % rows, np.floor(cc).astype(int) % cols]
px, py = (cc % 1 - .5) * 2, (r % 1 - .5) * 2
d = (np.abs(px) ** 3.6 + np.abs(py) ** 3.6) ** (1 / 3.6) + (fbm(40, 411, 3) - .5) * .20
dome = smooth(1.0, .72, d)
c = tint(rgb(.60, .59, .57), (.52 + .5 * ids[..., 0]) * (.75 + .4 * grain))
c = c * dome[..., None] + tint(rgb(.20, .18, .15), .6 + .6 * grain) * (1 - dome)[..., None]
wet = smooth(.50, .72, broad)
c *= (1 - .38 * wet)[..., None]
save("Cobble", c, dome * (.7 + .3 * ids[..., 1]) + .05 * grain, np.where(dome > .5, .62, .9) - .46 * wet, 3.6)

# Dirt yard: packed mud, gravel and leaves.
peb = smooth(.70, .78, noise(90, 501)) * smooth(.4, .6, fbm(12, 505, 3))
leaf = smooth(.80, .86, noise(70, 511)) * smooth(.45, .65, fbm(8, 515, 3))
c = tint(rgb(.30, .25, .19), .55 + .8 * fbm(16, 520, 5))
c = c * (1 - peb)[..., None] + tint(rgb(.45, .43, .40), .6 + .5 * grain) * peb[..., None]
c = c * (1 - leaf)[..., None] + tint(rgb(.42, .24, .10), .6 + .6 * grain) * leaf[..., None]
mud = smooth(.52, .70, fbm(5, 531, 5))
c *= (1 - .45 * mud)[..., None]
save("Yard", c, .5 * fbm(16, 520, 5) + .3 * peb + .12 * leaf - .25 * mud, .93 - .62 * mud * (1 - peb), 3.0)
