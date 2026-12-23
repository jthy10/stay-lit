"""Author the original tileable Blackridge town surfaces (colour, normal, AO/rough/metal).

Run inside Blender, which supplies numpy and the image reader:
    blender -b --python make-textures.py
Layouts are generated from noise and real-world dimensions. Timber grain and forest
litter come from the CC0 Poly Haven scans in Pipeline/NextIteration/Scans.
The blue channel of each mask holds surface height for parallax.
"""
import os, struct, zlib
import numpy as np
import bpy

N = 2048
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

def scan(folder, name, linear=False):
    """Read one of the project's CC0 scans as a tileable N x N array."""
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "NextIteration", "Scans", folder, name + ".jpg")
    image = bpy.data.images.load(os.path.abspath(root))
    w, h = image.size
    data = np.empty(w * h * 4, np.float32)
    image.pixels.foreach_get(data)
    data = data.reshape(h, w, 4)[::-1, :, :3].astype(np.float64)
    bpy.data.images.remove(image)
    rows, cols = np.arange(N) * h // N, np.arange(N) * w // N
    return data[rows][:, cols]

def grey(a): return a @ np.array([.3, .59, .11])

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

def save(name, colour, height, rough, depth):
    depth = depth * N / 1024
    dx = (np.roll(height, -1, 1) - np.roll(height, 1, 1)) * depth
    dy = (np.roll(height, -1, 0) - np.roll(height, 1, 0)) * depth
    length = np.sqrt(dx * dx + dy * dy + 1)
    png(name + "_N", np.stack([-dx / length * .5 + .5, -dy / length * .5 + .5, 1 / length * .5 + .5], -1))
    blur = height
    for s in (3, 7, 15):
        blur = (blur + np.roll(blur, s, 0) + np.roll(blur, -s, 0) + np.roll(blur, s, 1) + np.roll(blur, -s, 1)) / 5
    ao = np.clip(1 - 1.7 * np.maximum(0, blur - height), .25, 1)
    png(name + "_C", colour)
    png(name + "_M", np.stack([ao, np.clip(rough, .04, 1), (height - height.min()) / (np.ptp(height) + 1e-6)], -1))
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

fine = fbm(256, 71, 3)
pits = smooth(.66, .80, noise(300, 77)) * .6 + smooth(.70, .82, noise(140, 78)) * .4

# Brick, 180 cm square: 24 courses of 7.5 cm and 22.5 cm stretchers with recessed mortar.
ids, face, _ = bricks(24, 8, 8, 101, .5, 3.0)
chip = smooth(.60, .74, fbm(48, 111, 4))
tone = .70 + .30 * ids[..., 0]
fired = ids[..., 1][..., None]
clay = (rgb(.56, .37, .30) * (1 - fired) + rgb(.47, .34, .29) * fired) * (tone * (.80 + .22 * grain + .20 * fine))[..., None]
burnt = (ids[..., 2] > .90)[..., None]
clay = np.where(burnt, clay * rgb(.62, .64, .70), clay) * (1 - .35 * pits)[..., None]
lime = tint(rgb(.50, .48, .44), .70 + .26 * grain + .24 * fine)
c = clay * face[..., None] + lime * (1 - face[..., None])
soot = smooth(.46, .80, stain)
c = c * (1 - .30 * soot)[..., None]
bloom = smooth(.60, .80, broad) * (.4 + .6 * fine)
c = c * (1 - .18 * bloom)[..., None] + (.18 * bloom)[..., None] * rgb(.66, .64, .60)
h = face * (.74 + .16 * ids[..., 2]) - .26 * chip * face - .10 * pits * face + .07 * grain + .05 * fine
save("Brick", c, h, .90 - .10 * face * ids[..., 0] + .06 * fine, 2.6)

# Clapboard, 180 cm square: 14 lapped boards, flaking paint over scanned grey timber.
r = Y / N * 14; board = r.astype(int); f = r % 1
shift = np.random.default_rng(7).random(14)[board]
planks = scan("weathered_planks", "Diffuse")
if np.abs(np.diff(grey(planks), axis=1)).mean() > np.abs(np.diff(grey(planks), axis=0)).mean():
    planks = np.swapaxes(planks, 0, 1)
fibre = grey(planks); fibre = np.clip((fibre - fibre.mean()) / (fibre.std() * 4) + .5, 0, 1)
g = np.random.default_rng(131).random((420, 26)); u, v = X / N * 26, Y / N * 420
i, j, fu = u.astype(int) % 26, v.astype(int) % 420, u % 1; fu = fu * fu * (3 - 2 * fu)
flake = g[j, i] * (1 - fu) + g[j, (i + 1) % 26] * fu
peel = smooth(.60, .635, fbm(9, 133, 6) * .62 + .22 * flake + .16 * (1 - f) + .06 * (shift - .5))
joint = smooth(0, 5, np.abs((X / N + shift) % 1 - .5) * N)
paint = tint(rgb(.80, .79, .75), .90 + .08 * grain + .06 * (shift - .5) + .06 * fibre)
wood = tint(rgb(.40, .37, .33), .50 + .95 * fibre)
c = paint * (1 - peel)[..., None] + wood * peel[..., None]
c *= (.40 + .60 * smooth(0, .09, f))[..., None] * (1 - .22 * smooth(.45, .8, drip))[..., None] * (.55 + .45 * joint)[..., None]
h = f * .60 - .06 * peel + .05 * fibre * (.3 + peel) - .5 * (1 - smooth(0, .06, f)) - .22 * (1 - joint)
save("Siding", c, h, .56 + .32 * peel + .08 * grain, 2.4)

# Slate shingles in staggered courses.
ids, face, f = bricks(14, 10, 3, 201, .5, 2.5)
lip = smooth(0, .10, f)
c = tint(rgb(.56, .57, .60), (.66 + .26 * ids[..., 0]) * (.72 + .3 * grain + .22 * fine))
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
c *= (1 - .24 * smooth(.45, .85, drip))[..., None] * (1 - .55 * cracks)[..., None]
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
c = tint(rgb(.60, .59, .57), (.62 + .30 * ids[..., 0]) * (.75 + .4 * grain))
c = c * dome[..., None] + tint(rgb(.20, .18, .15), .6 + .6 * grain) * (1 - dome)[..., None]
wet = smooth(.50, .72, broad)
c *= (1 - .38 * wet)[..., None]
save("Cobble", c * (.86 + .28 * fine)[..., None], dome * (.7 + .3 * ids[..., 1]) + .05 * grain + .04 * fine, np.where(dome > .5, .62, .9) - .46 * wet, 3.6)

# Yard: scanned forest litter sinking into dark wet mud.
litter = scan("forrest_ground_03", "Diffuse"); relief = grey(scan("forrest_ground_03", "Displacement")); rub = scan("forrest_ground_03", "arm")[..., 1]
relief = (relief - relief.min()) / np.ptp(relief)
mud = smooth(.50, .66, fbm(5, 531, 5) * .75 + .25 * (1 - relief))
soil = tint(rgb(.20, .165, .13), .62 + .5 * grain + .25 * fine)
c = litter * (1 - mud)[..., None] + soil * mud[..., None]
save("Yard", c, relief * (1 - .7 * mud) + .08 * grain * mud, rub * (1 - mud) + (.42 + .2 * grain) * mud, 2.6)
