"""Build the rain, blizzard and thunder beds from real recordings (weather-sources.txt).
python weather.py <raw folder> <out folder>     Any Python with numpy. Then run weather_only.py in the editor.

Every bed is a long stereo loop, joined to its own beginning over several seconds. Each has a different
length, so layers playing together do not line up again for hours. Recordings are evened out band by band
over a few seconds, which takes out passing cars and bumps but leaves every single drop alone."""
import os, struct, sys
import numpy as np
RAW, OUT = sys.argv[1], sys.argv[2]; SR = 48000; TO = 32000; rng = np.random.default_rng(77)
def read(name, start=0, length=1e9):
    b = open(os.path.join(RAW, name + ".wav"), "rb").read(); o = 12
    while o + 8 <= len(b):
        k, s = b[o:o + 4], struct.unpack("<I", b[o + 4:o + 8])[0]
        if k == b"fmt ": _, ch, sr, _, _, bits = struct.unpack("<HHIIHH", b[o + 8:o + 24])
        if k == b"data": break
        o += 8 + s + (s & 1)
    by = bits // 8; f = ch * by; d = b[o + 8:o + 8 + s]; n = len(d) // f; a = int(start * sr); m = int(min(length, (n - a) / sr)) * sr; d = d[a * f:(a + m) * f]
    if bits == 16: x = np.frombuffer(d, "<i2") / 32768.
    elif bits == 32: x = np.frombuffer(d, "<i4") / 2. ** 31
    else: q = np.frombuffer(d, "u1").reshape(-1, 3).astype(np.int32); x = ((q[:, 0] << 8 | q[:, 1] << 16 | q[:, 2] << 24) >> 8) / 2. ** 23
    return resample(x.reshape(-1, ch)[:, :2].astype(np.float32), sr, SR)
def resample(x, a, b):
    if a == b: return x
    n = len(x) // a * a; X = np.fft.rfft(x[:n], axis=0); m = n // a * b; k = m // 2 + 1; Y = np.zeros((k, 2), X.dtype); j = min(k, len(X)); Y[:j] = X[:j]; return (np.fft.irfft(Y, m, axis=0) * m / n).astype(np.float32)
def eq(x, curve):
    """Zero-phase filter. curve: (Hz, dB) points, straight lines between them on a log scale."""
    f = np.fft.rfftfreq(len(x), 1 / SR); hz, db = zip(*curve); g = 10 ** (np.interp(np.log(np.maximum(f, 5)), np.log(hz), db) / 20); return np.fft.irfft(np.fft.rfft(x, axis=0) * g[:, None], len(x), axis=0).astype(np.float32)
def even(x, pull=.75, window=2.5):
    edges = (20, 140, 400, 1100, 3000, 7000, 24000); f = np.fft.rfftfreq(len(x), 1 / SR); X = np.fft.rfft(x, axis=0); y = np.zeros_like(x); t = np.arange(len(x)) / SR; h = int(SR * .25)
    for lo, hi in zip(edges, edges[1:]):
        w = np.sqrt(np.clip(np.log(np.maximum(f, 1) / lo * 1.12) / .23, 0, 1) * np.clip(np.log(hi * 1.12 / np.maximum(f, 1)) / .23, 0, 1)); b = np.fft.irfft(X * (w * w)[:, None], len(x), axis=0)
        # The median of short blocks follows the wash and ignores single drops.
        e = np.sqrt((b[:len(b) // h * h] ** 2).mean(1).reshape(-1, h).mean(1) + 1e-14); r = max(1, int(window / .25 / 2)); e = np.array([np.median(e[max(0, i - r):i + r + 1]) for i in range(len(e))]); e = np.convolve(np.pad(e, r, "edge"), np.ones(2 * r + 1) / (2 * r + 1), "valid")
        y += (b * np.interp(t, (np.arange(len(e)) + .5) * .25, np.clip((np.median(e) / e) ** pull, .1, 4))[:, None]).astype(np.float32)
    return y
def join(a, b, s): # equal power, because the two sides are unrelated noise
    n = int(s * SR); u = np.linspace(0, np.pi / 2, n)[:, None]; return np.vstack([a[:-n], a[-n:] * np.cos(u) + b[:n] * np.sin(u), b[n:]]).astype(np.float32)
def loop(x, length, s=6): # the tail that runs past the end is laid over the beginning
    n, k = int(length * SR), int(s * SR); assert len(x) >= n + k, (len(x) / SR, length); u = np.linspace(0, np.pi / 2, k)[:, None]; y = x[:n].copy(); y[:k] = x[:k] * np.sin(u) + x[n:n + k] * np.cos(u); return y
def fill(x, length, s=6): # shorter recordings repeat at another speed, so nothing comes back the same
    y = x; k = 0
    while len(y) < length * SR: k += 1; q = resample(x, SR, SR + (2400, -1920, 1200)[k % 3 - 1]); y = join(y, q[int(3 * SR):], s)
    return y
def kweigh(x):
    f = np.fft.rfftfreq(len(x), 1 / SR); z = np.exp(-2j * np.pi * f / SR); h = lambda b, a: (b[0] + b[1] * z + b[2] * z * z) / (1 + a[0] * z + a[1] * z * z)
    return np.fft.irfft(np.fft.rfft(x, axis=0) * (h((1.53512485958697, -2.69169618940638, 1.19839281085285), (-1.69065929318241, .73248077421585)) * h((1, -2, 1), (-1.99004745483398, .99007225036621)))[:, None], len(x), axis=0)
def loud(x, peak=False): # LUFS (BS.1770); peak: the loudest 400 ms
    y = (kweigh(x) ** 2).sum(1); w = int(.1 * SR); p = y[:len(y) // w * w].reshape(-1, w).mean(1); p = np.convolve(p, np.ones(4) / 4, "valid"); q = p[p > 10 ** -6.93]; return -.691 + 10 * np.log10(p.max() if peak else q[q > q.mean() * .1].mean())
def level(x, db): return x * 10 ** ((db - loud(x)) / 20)
def limit(x, top): # look-ahead limiter: rounds off the odd drop that landed on the microphone
    h = 96; n = len(x) // h * h; p = np.abs(x).max(1); g = np.minimum(1, top / (np.append(p[:n].reshape(-1, h).max(1), p[n:].max() if len(p) > n else 0) + 1e-9)); r = 12
    g = np.array([g[max(0, i - r):i + r + 1].min() for i in range(len(g))]); g = np.convolve(np.pad(g, r, "wrap"), np.ones(2 * r + 1) / (2 * r + 1), "valid"); return x * np.interp(np.arange(len(x)), (np.arange(len(g)) + .5) * h, g)[:, None]
def width(x, w): m = x.mean(1, keepdims=True); return m + (x - m) * w
def save(name, x, db=-24, peak=False):
    x = resample(x, SR, TO); x = x.astype(np.float32); up = x if TO == SR else resample(x, TO, SR); x = x * 10 ** ((db - loud(up, peak)) / 20); x = limit(x, .84)
    q = np.round(x * 32767 + rng.random(x.shape) - rng.random(x.shape)).clip(-32768, 32767).astype("<i2").tobytes()
    open(os.path.join(OUT, name + ".wav"), "wb").write(b"RIFF" + struct.pack("<I", 36 + len(q)) + b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, 2, TO, TO * 4, 4, 16) + b"data" + struct.pack("<I", len(q)) + q); print(name, len(x) / TO, "s", flush=True)
os.makedirs(OUT, exist_ok=True)

# --- Blackridge. The wash of a whole town, heard from a street: no sharp top, so it never turns into hiss.
SOFT = ((40, -30), (110, -6), (220, 0), (1200, 0), (2600, -4), (5000, -10), (9000, -18), (15000, -30))
L = 83; far = level(loop(eq(even(read("r_pit")), SOFT), L), -26) + level(loop(eq(even(read("r_medium", 5)), SOFT), L), -28) + level(loop(eq(fill(even(read("r_porch")), L + 6), SOFT), L), -27)
save("RainFar", far)
# Close by: single drops on concrete, puddles and a gutter running over. The passing car at 28 s is cut out.
OPEN = ((60, -40), (170, -8), (350, 0), (3500, 0), (6500, -3), (11000, -7), (16000, -14))
alley = join(even(read("r_alley", 2, 23)), even(read("r_alley", 32, 35)), 3); L = 61
near = level(loop(fill(eq(alley, OPEN), L + 6), L), -26) + level(loop(eq(even(read("r_puddle", 8)), OPEN), L), -26) + level(loop(eq(even(read("r_gutter", 20)), OPEN), L), -29) + level(loop(eq(even(read("r_urban", 30)), OPEN), L), -30)
save("RainNear", near)
# Under a roof: the drumming overhead, dull and wide, with water running down the outside.
ROOF = ((50, -14), (120, 0), (500, 1), (1000, -3), (2200, -13), (5000, -26), (12000, -44))
L = 73; roof = level(loop(eq(even(read("r_metal")), ROOF), L), -25) + level(loop(eq(even(read("r_drain", 4)), ROOF), L), -33) + level(loop(eq(even(read("r_pit", 30)), ROOF), L), -29)
save("RainRoof", roof)
# Weather moving over the roofs.
L = 97; save("WindTown", level(loop(eq(even(read("w_wires", 0, 110), .35, 6), ((30, -20), (70, -3), (150, 0), (600, 0), (1500, -7), (4000, -22), (12000, -45))), L), -26) + level(loop(eq(even(read("w_open", 20), .5, 6), ((30, -20), (60, -4), (300, 0), (12000, -20))), L), -31))

# --- Skybreak. Steady snow-laden wind on the plateau.
COLD = ((25, -24), (60, -5), (140, 0), (1800, 0), (5000, -2), (12000, -8))
L = 89; save("Blizzard", level(loop(eq(even(read("w_bliz", 3, 110), .5, 5), COLD), L), -26) + level(loop(fill(eq(even(read("w_desert"), .3, 6), COLD), L + 6), L), -28))
# The whiteout: a harsh, whistling gale. Its own gusts are left alone.
L = 71; save("Gale", level(loop(fill(eq(read("w_harsh"), COLD), L + 6), L), -26) + level(loop(eq(read("w_wires", 118), COLD), L), -26) + level(loop(eq(read("w_bliz", 100), COLD), L), -30))
# Howling through cables and gaps.
L = 79; lines = eq(read("w_power", 20, 100), ((60, -30), (120, -4), (180, 0), (2500, 0), (8000, -14))); howl = level(loop(lines, L), -26); gaps = fill(eq(read("w_howl"), ((90, -30), (170, 0), (2000, 0), (6000, -20))), L + 6); howl += level(loop(gaps, L), -26)
cry = eq(read("w_vocal"), ((90, -30), (170, 0), (3000, 0), (8000, -20))); cry *= np.sin(np.linspace(0, np.pi, len(cry)))[:, None] ** .5
for at, gain, side in ((9, .5, .3), (37, .8, -.35), (61, .4, .1)): i = int(at * SR); howl[i:i + len(cry)] += level(cry, -27) * gain * np.array([1 - side, 1 + side])
save("Howl", howl)
# The same storm heard from inside: pressure on the walls and moaning in the attic.
L = 67; save("StormIn", level(loop(eq(even(read("w_attic"), .5, 5), ((25, -16), (60, -3), (120, 0), (700, 0), (2000, -12), (9000, -40))), L), -26) + level(loop(fill(eq(read("w_howl"), ((60, -20), (150, 0), (900, -2), (3000, -20))), L + 6), L), -29))

# --- Real thunder: two close enough to crack, two far off. Levels are for the loudest moment.
for i, (name, a, s, db) in enumerate((("t_boom", 6, 20, -13), ("t_crack", 7, 17, -13), ("t_deep", 0, 26, -16), ("t_mount", 1, 10, -16))):
    x = read(name, a, s); k = int(4 * SR); x[-k:] *= np.linspace(1, 0, k)[:, None] ** 1.5; x[:2400] *= np.linspace(0, 1, 2400)[:, None]; save("Storm%d" % i, eq(x, ((20, -20), (35, 0), (6000, 0), (14000, -18))), db, True)
