"""Procedural noise maps for the surface pass, and one HDR sky for each district.

Run with any Python that has numpy (Blender's works), once per job, or several at the same time:
    python make-surface.py detail
    python make-surface.py sky night|smoke|polar
Detail maps wrap. R and G hold the slope, B the height and A how much rougher the spot is.
"""
import os, struct, sys
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "Maps")
os.makedirs(OUT, exist_ok=True)

def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)

# ---- wrapping detail maps ---------------------------------------------------------------
S = 1024
def write_tga(name, a):
    a = (np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)[..., [2, 1, 0, 3]]
    h, w = a.shape[:2]
    with open(os.path.join(OUT, name + ".tga"), "wb") as f:
        f.write(struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, w, h, 32, 40) + a.tobytes())

def field(rng, sx, sy=None):
    """Smooth noise with a feature size of sx by sy pixels."""
    sy = sy or sx
    f = np.fft.fftfreq(S)
    k = np.exp(-2 * np.pi ** 2 * ((f[None] * sx) ** 2 + (f[:, None] * sy) ** 2))
    a = np.fft.ifft2(np.fft.fft2(rng.standard_normal((S, S))) * k).real
    return a / a.std()

def fbm(rng, size, octaves, gain=.55, sy=None):
    out, amp = 0, 1
    for o in range(octaves):
        out = out + amp * field(rng, size / 2 ** o, (sy or size) / 2 ** o)
        amp *= gain
    return out / out.std()

def cells(rng, count):
    """Distance to the nearest and second nearest point on a wrapping plane, and the nearest id."""
    g = int(np.sqrt(count)); p = (np.stack(np.meshgrid(np.arange(g), np.arange(g)), -1) + rng.random((g, g, 2)) * .92) * S / g
    y, x = np.mgrid[0:S, 0:S].astype(np.float32); cx, cy = (x * g / S).astype(int), (y * g / S).astype(int)
    a = np.full((S, S), 1e9, np.float32); b = a.copy(); who = np.zeros((S, S), np.int32)
    for j in range(-2, 3):
        for i in range(-2, 3):
            q = p[(cy + j) % g, (cx + i) % g]; dx = np.abs(q[..., 0] - x); dy = np.abs(q[..., 1] - y)
            d = np.hypot(np.minimum(dx, S - dx), np.minimum(dy, S - dy)); near = d < a
            b = np.where(near, a, np.minimum(b, d)); who = np.where(near, (cy + j) % g * g + (cx + i) % g, who); a = np.where(near, d, a)
    return a * g / S, b * g / S, who

def detail(name, h, strength, rough):
    h = h - h.mean(); h = h / (np.abs(h).max() + 1e-6)
    dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * strength; dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * strength
    write_tga(name, np.stack([.5 + .5 * np.clip(dx, -1, 1), .5 + .5 * np.clip(dy, -1, 1), .5 + .5 * h, np.clip(rough, 0, 1)], -1))
    print("DETAIL", name, "slope", float(np.abs(dx).mean()))

def details():
    r = np.random.default_rng(21)
    # Mineral grit: sand grains, pin holes and a few hair cracks. Concrete, brick, plaster, asphalt, rock.
    a, b, who = cells(r, 5200); grain = np.sqrt(np.clip(1 - a * 1.5, 0, 1)) * r.random(5300)[who % 5300]
    pit = smooth(1.5, 2.5, field(r, 3.2)); crack = np.exp(-(fbm(r, 90, 5) / .030) ** 2) * smooth(-.1, .9, field(r, 110))
    detail("T_Grit", .5 * grain + .26 * fbm(r, 14, 4) * .4 - .55 * pit - .5 * crack, 5.5, .5 + .16 * fbm(r, 26, 4) + .3 * pit)
    # Packed soil: pebbles of two sizes pressed into fine earth, with small roots and dried seams.
    a, b, who = cells(r, 420); keep = r.random(500)[who % 500]; big = np.sqrt(np.clip(1 - (a / (.18 + .34 * keep)) ** 2, 0, 1)) * (keep > .52)
    a2, b2, w2 = cells(r, 5000); keep2 = r.random(5100)[w2 % 5100]; small = np.sqrt(np.clip(1 - (a2 / (.2 + .34 * keep2)) ** 2, 0, 1)) * (keep2 > .35)
    a3, b3, _ = cells(r, 120); seam = smooth(.09, .0, b3 - a3 + .05 * field(r, 9)) * smooth(-.4, .5, field(r, 130))
    detail("T_Soil", .95 * big + .34 * small * (1 - big) + .20 * fbm(r, 40, 6) - .45 * seam, 7, .62 - .30 * big + .10 * fbm(r, 20, 4))
    # Wood fibres along V, split here and there. Bark uses it too.
    grainy = fbm(r, 2.4, 2, .6, 150) * .5 + fbm(r, 9, 3, .6, 320) * .5; split = smooth(1.7, 2.6, field(r, 2.0, 120))
    detail("T_Fibre", .5 * grainy - 1.5 * split, 5, .5 + .12 * grainy + .3 * split)
    # Metal: brushed scratches in random directions, dents and pitting.
    y, x = np.mgrid[0:S, 0:S].astype(np.float32); scratch = np.zeros((S, S), np.float32)
    for _ in range(520):
        ang = r.normal(.35, .55) if r.random() < .7 else r.uniform(0, np.pi); n = int(r.uniform(60, 420)); t = np.arange(n * 2) / 2
        bend = r.normal(0, .0006); px = r.uniform(0, S) + np.cos(ang + bend * t) * t; py = r.uniform(0, S) + np.sin(ang + bend * t) * t
        np.maximum.at(scratch, (py.astype(int) % S, px.astype(int) % S), r.uniform(.2, 1) * np.sin(np.linspace(0, np.pi, n * 2)))
    f = np.fft.fftfreq(S); k = np.exp(-2 * np.pi ** 2 * .55 ** 2 * (f[None] ** 2 + f[:, None] ** 2)); scratch = np.fft.ifft2(np.fft.fft2(scratch) * k).real
    pit = smooth(2.0, 3.0, field(r, 2.6)) * smooth(-.2, 1.0, field(r, 80))
    detail("T_Scratch", -.5 * scratch - .55 * pit + .10 * fbm(r, 60, 3), 5, .42 + .13 * fbm(r, 34, 5) + .45 * scratch + .4 * pit)
    # A plain weave, slightly uneven.
    n = 92; u, v = x * n / S + .10 * field(r, 40), y * n / S + .10 * field(r, 40); over = ((np.floor(u) + np.floor(v)) % 2) < .5
    warp = np.abs(np.sin(np.pi * u)) ** .6 * (.6 + .4 * np.abs(np.sin(np.pi * v))); weft = np.abs(np.sin(np.pi * v)) ** .6 * (.6 + .4 * np.abs(np.sin(np.pi * u)))
    detail("T_Weave", np.where(over, warp, weft) * .5 + .16 * fbm(r, 60, 3) * .4, 3.2, .5 + .10 * fbm(r, 12, 3))
    # Wind-packed snow: crystals over soft ripples. A is the glint mask.
    a, b, who = cells(r, 9000); tilt = r.random(9200)[who % 9200]; ripple = fbm(r, 70, 4, .5, 30)
    detail("T_Crystal", .34 * ripple + .30 * tilt * np.clip(1 - a, 0, 1) + .12 * fbm(r, 6, 2) * .4, 5, (tilt > .93) * np.clip(1.2 - a * 1.4, 0, 1))

# ---- skies --------------------------------------------------------------------------------
W = int(os.environ.get("SKY_WIDTH", 4096)); H = W // 2  # a small width gives a quick preview
def noise3(p, seed):
    """Gradient noise at float32 points p (...,3), worked in strips that fit the processor's cache."""
    flat = p.reshape(-1, 3); out = np.empty(len(flat), np.float32)
    for i in range(0, len(flat), 65536): out[i:i + 65536] = strip(flat[i:i + 65536], seed)
    return out.reshape(p.shape[:-1])
def strip(p, seed):
    c = np.floor(p).astype(np.int32); f = p - c; u = f * f * f * (f * (f * 6 - 15) + 10); out = 0
    for dz in (0, 1):
        for dy in (0, 1):
            for dx in (0, 1):
                h = (c[..., 0] + dx).astype(np.uint32) * np.uint32(73856093) ^ (c[..., 1] + dy).astype(np.uint32) * np.uint32(19349663) ^ (c[..., 2] + dz).astype(np.uint32) * np.uint32(83492791) ^ np.uint32(seed * 2654435761 % 2 ** 32)
                h = (h ^ (h >> np.uint32(13))) * np.uint32(1274126177); h ^= h >> np.uint32(16)
                g = ((h & 1).astype(np.float32) * 2 - 1) * (f[..., 0] - dx) + ((h >> 1 & 1).astype(np.float32) * 2 - 1) * (f[..., 1] - dy) + ((h >> 2 & 1).astype(np.float32) * 2 - 1) * (f[..., 2] - dz)
                out = out + g * (u[..., 0] if dx else 1 - u[..., 0]) * (u[..., 1] if dy else 1 - u[..., 1]) * (u[..., 2] if dz else 1 - u[..., 2])
    return out
def turb(p, seed, octaves, gain=.52):
    out, amp = 0, 1
    for o in range(octaves):
        out = out + amp * noise3(p * 2.03 ** o + o * 17.3, seed + o); amp *= gain
    return out

def write_hdr(name, lin):
    h, w = lin.shape[:2]; top = lin.max(-1); e = np.where(top > 1e-9, np.floor(np.log2(np.maximum(top, 1e-9))) + 1, 0); rgbe = np.zeros((h, w, 4), np.uint8)
    rgbe[..., :3] = np.clip(lin / 2.0 ** e[..., None] * 256, 0, 255); rgbe[..., 3] = np.where(top > 1e-9, e + 128, 0)
    with open(os.path.join(OUT, name + ".hdr"), "wb") as f:
        f.write(b"#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y %d +X %d\n" % (h, w))
        for row in rgbe:
            f.write(bytes((2, 2, w >> 8, w & 255)))
            for c in range(4):
                line = row[:, c].tobytes()
                f.write(b"".join(bytes((len(line[i:i + 128]),)) + line[i:i + 128] for i in range(0, w, 128)))

def read_hdr(path):
    b = open(path, "rb").read(); i = b.index(b"\n\n") + 2; j = b.index(b"\n", i); h, w = [int(x) for x in b[i:j].split()[1::2]]; d = b[j + 1:]; e = np.zeros((h, 4, w), np.uint8); k = 0
    for y in range(h):
        k += 4
        for c in range(4):
            x = 0
            while x < w:
                n = d[k]; k += 1
                if n > 128: e[y, c, x:x + n - 128] = d[k]; k += 1; x += n - 128
                else: e[y, c, x:x + n] = np.frombuffer(d, np.uint8, n, k); k += n; x += n
    e = e.transpose(0, 2, 1); return e[..., :3] * np.exp2(e[..., 3:].astype(np.float32) - 136)
def blur(a, r):
    """Three box passes; the sky wraps sideways."""
    r = max(1, int(r))
    for _ in range(3):
        for axis, mode in ((0, "edge"), (1, "wrap")):
            pad = [(0, 0)] * a.ndim; pad[axis] = (r + 1, r); c = np.cumsum(np.pad(a, pad, mode=mode), axis=axis, dtype=np.float64); n = a.shape[axis]
            a = ((np.take(c, range(2 * r + 1, 2 * r + 1 + n), axis) - np.take(c, range(n), axis)) / (2 * r + 1)).astype(np.float32)
    return a

def sky(kind):
    """The painted night (Render/Maps/T_night.hdr) enlarged, with cloud detail below its own resolution, a moon of
    true brightness and the light of the district: rain town, burning forest or polar plateau."""
    base = read_hdr(os.path.join(HERE, "..", "Render", "Maps", "T_night.hdr")); h0, w0 = base.shape[:2]
    y, x = (np.arange(H) + .5) * h0 / H - .5, (np.arange(W) + .5) * w0 / W - .5; y0, x0 = np.floor(y).astype(int), np.floor(x).astype(int); fy, fx = (y - y0)[:, None, None].astype(np.float32), (x - x0)[None, :, None].astype(np.float32)
    row = lambda q: np.clip(q, 0, h0 - 1); col = lambda q: q % w0
    lin = (base[row(y0)][:, col(x0)] * (1 - fx) + base[row(y0)][:, col(x0 + 1)] * fx) * (1 - fy) + (base[row(y0 + 1)][:, col(x0)] * (1 - fx) + base[row(y0 + 1)][:, col(x0 + 1)] * fx) * fy
    v, u = (np.mgrid[0:H, 0:W].astype(np.float32) + .5) / np.array([H, W], np.float32)[:, None, None]; el, az = (.5 - v) * np.pi, u * 2 * np.pi
    d = np.stack([np.cos(az) * np.cos(el), np.sin(az) * np.cos(el), np.sin(el)], -1).astype(np.float32); up = d[..., 2]
    ma, me = 441.5 / 2048 * 2 * np.pi, (.5 - 367.1 / 1024) * np.pi; moon = np.array([np.cos(ma) * np.cos(me), np.sin(ma) * np.cos(me), np.sin(me)], np.float32); ang = np.degrees(np.arccos(np.clip(d @ moon, -1, 1)))
    lum = lambda a: a @ np.array([.2126, .7152, .0722], np.float32); log = np.log2(lum(lin) + .002); k = W / 4096
    # The painting is 8 bits deep: melt its banding away and sharpen only what stands out above it.
    core = lambda q, t: np.sign(q) * np.maximum(np.abs(q) - t, 0); calm = blur(log, 9 * k); lin = lin * np.exp2(calm - log)[..., None] * np.exp2(core(log - calm, .16))[..., None]
    crisp = .85 * core(log - blur(log, 3 * k), .10) + .35 * core(log - blur(log, 14 * k), .22)
    aloft = smooth(-.01, .10, up); warp = np.stack([noise3(d * 9 + i * 7, 60 + i) for i in range(3)], -1); billow = turb((d * np.array([1, 1, 1.9], np.float32) + warp * .006) * 22, 70, 5, .55)
    lin = lin * np.exp2(np.clip(crisp, -1.6, 1.6) + aloft * billow * .50)[..., None]
    veil = smooth(.8, -.3, billow + .4 * (log - blur(log, 40 * k))); lin = lin + ((smooth(1.05, .92, ang) * (70 * veil + 14) + np.exp(-ang / 2.2) * 2.2 + np.exp(-ang / 9) * .22) * aloft)[..., None] * np.array([.80, .90, 1.0], np.float32)
    g = lum(lin)[..., None]; low = np.exp(-np.abs(up) * 7)[..., None]; r = np.random.default_rng(12)
    if kind == "smoke":  # smoke hides the blue; the fire line lights it from below, in patches
        fire = smooth(-.45, .55, noise3(np.stack([np.cos(az) * 2.2, np.sin(az) * 2.2, up * 3], -1).astype(np.float32), 31))[..., None]
        lin = g * np.array([1.08, .86, .74], np.float32) * .80 + lin * .12; lin = lin * (1 - .45 * low) + low * (.22 + .9 * fire) * np.array([.30, .082, .018], np.float32) * (.55 + 7 * np.minimum(g, .12)) * (.75 + .5 * np.clip(billow + .5, 0, 1))[..., None]
    if kind == "polar":  # colder and clearer, with stars in the gaps and a faint aurora opposite the moon
        lin = g * np.array([.80, .98, 1.16], np.float32) * .72 + lin * np.array([.55, .95, 1.1], np.float32) * .28; gap = smooth(.05, .5, noise3(d * 2.6, 44) * 1.3 + .18) * smooth(.10, .35, up) * smooth(7, 26, ang)
        n = 5200; z = r.uniform(.08, 1, n); f = np.zeros((H, W), np.float32); np.add.at(f, (((.5 - np.arcsin(z) / np.pi) * H).astype(int), r.integers(0, W, n)), r.pareto(1.7, n).clip(0, 16) + .12); s = f * .6
        for ax, q in ((0, 1), (0, -1), (1, 1), (1, -1)): s = s + np.roll(f, q, ax) * .1
        lin = lin * (1 - .5 * gap)[..., None] + (s * gap * .30)[..., None] * np.array([.86, .94, 1.0], np.float32)
        aa = (az - ma) % (2 * np.pi) - np.pi; line = .34 + .09 * np.sin(aa * 2.3 + 1) + .04 * np.sin(aa * 5.1); fold = noise3(np.stack([np.cos(az) * 14, np.sin(az) * 14, up * .7], -1).astype(np.float32), 9); rise = np.where(up > line, np.exp(-(up - line) / .17), np.exp((up - line) / .03))
        c = rise * np.clip(.62 + .8 * fold, .12, 1.4) * smooth(1.8, .3, np.abs(aa)) * (.35 + .65 * gap); t = smooth(0, .24, up - line)[..., None]
        lin = lin + c[..., None] * (np.array([.012, .115, .070], np.float32) * (1 - t) + np.array([.030, .030, .085], np.float32) * t)
    weight = np.cos(el)[..., None]; mean = float(((np.minimum(lin, 4) * weight).sum((0, 1)) / weight.sum()).mean()); lin = np.maximum(lin * ({"night": .056, "smoke": .054, "polar": .058}[kind] / mean), 0).astype(np.float32)
    write_hdr("T_sky_" + kind, lin); print("SKY", kind, "peak %.1f" % lin.max(), "mean before %.3f" % mean)

if __name__ == "__main__":
    details() if sys.argv[1] == "detail" else sky(sys.argv[2])
