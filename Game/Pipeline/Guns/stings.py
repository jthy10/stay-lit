"""Makes the reward sounds from scratch: Feat0-3 for the four tiers of achievement, Streak1-5 for kill streaks.
    python stings.py OUTPUT_FOLDER
Everything is in D minor, so any two of them can overlap. Import with STAYLIT_SOUNDS_ONLY=1 and arsenal.py.
"""
import sys, os, wave
import numpy as np
OUT = sys.argv[1]; SR = 48000; os.makedirs(OUT, exist_ok=True)
def T(n): return np.arange(int(SR * n)) / SR
def noise(n, seed, low, high):
    x = np.fft.rfft(np.random.default_rng(seed).standard_normal(n)); f = np.fft.rfftfreq(n, 1 / SR)
    x *= np.exp(-(low / np.maximum(f, 1)) ** 4) * np.exp(-(f / high) ** 2); y = np.fft.irfft(x, n); return y / np.abs(y).max()
def sweep(f): return np.sin(2 * np.pi * np.cumsum(f) / SR)
def low(x, cut):  # a gentle low pass whose corner may move
    y = np.empty_like(x); a = 1 - np.exp(-2 * np.pi * np.broadcast_to(cut, x.shape) / SR); s = 0.
    for i in range(len(x)): s += a[i] * (x[i] - s); y[i] = s
    return y
def put(mix, y, at, gain=1.):
    a = int(at * SR); n = min(len(y), len(mix) - a)
    if n > 0: mix[a:a + n] += y[:n] * gain
def hz(note): return 440 * 2 ** ((note - 69) / 12)
def boom(size=1., n=1.6):  # the chest hit under everything
    x = T(n); y = sweep(38 + 105 * np.exp(-x * 19)) * np.exp(-x * (4.2 / size)); y = np.tanh(y * 2.2)
    return y + noise(len(x), 5, 60, 900) * np.exp(-x * 24) * .7 + noise(len(x), 6, 1500, 9000) * np.exp(-x * 60) * .35
def brass(notes, n, bite=1.):  # detuned saws with the filter snapping open, like a low horn stab
    x = T(n); y = np.zeros(len(x))
    for note in notes:
        for d, g in ((-.0045, .8), (0, 1), (.0052, .8)):
            f = hz(note) * (1 + d); p = f * x; k = max(1, min(26, int(9000 / f)))
            for h in range(1, k + 1): y += g * np.sin(2 * np.pi * h * p + note * h) / h
    cut = 260 + 4300 * bite * np.exp(-x * 5.5) * np.minimum(1, x * 90); y = low(low(y, cut), cut)
    return y / np.abs(y).max() * np.minimum(1, x * 260) * np.exp(-x * 2.1)
def steel(f, n, ring=5.):  # a struck plate: partials that do not line up
    x = T(n); y = np.zeros(len(x))
    for r, g, d in ((1, 1, 1), (2.76, .6, 1.6), (5.4, .36, 2.6), (8.93, .2, 4), (1.503, .3, 1.2)): y += g * np.sin(2 * np.pi * f * r * x) * np.exp(-x * ring * d)
    return y * np.minimum(1, x * 2000)
def rise(n, top):  # power coming up: air, and a tone that climbs three octaves
    x = T(n); u = x / n; f = hz(top - 36) * 2 ** (3 * u ** 1.6); y = low(np.sign(sweep(f)) * .5 + np.sign(sweep(f * 1.006)) * .5, 300 + 5200 * u ** 2)
    trem = .62 + .38 * np.sign(np.sin(2 * np.pi * np.cumsum(9 + 26 * u) / SR)); return (y * trem * .55 + noise(len(x), 11, 900, 7800) * .6 * u) * u ** 2.1
def shimmer(note, n, count, seed=2):  # quick bright notes running upward into the tail
    y = np.zeros(int(SR * n)); steps = [0, 3, 7, 12, 15, 19, 24, 27, 31]
    for i in range(count):
        x = T(.9); f = hz(note + steps[i]); put(y, (np.sin(2 * np.pi * f * x + 1.6 * np.sin(2 * np.pi * f * 2.003 * x) * np.exp(-x * 9))) * np.exp(-x * 5) * np.minimum(1, x * 400), i * .052, .5 * .93 ** i)
    return y
def room(y, wet=.3, n=1.5):  # a dark hall behind it
    x = T(n); k = noise(len(x), 77, 160, 5200) * np.exp(-x * 4.4); size = len(y) + len(k); z = np.fft.irfft(np.fft.rfft(y, size) * np.fft.rfft(k, size), size)[:len(y)]
    return y + z / np.abs(z).max() * np.abs(y).max() * wet
def save(name, y, peak=.9):
    y = np.tanh(y / np.abs(y).max() * 1.7); y = y / np.abs(y).max() * peak; k = int(SR * .12); y[-k:] *= np.linspace(1, 0, k) ** 2
    with wave.open(os.path.join(OUT, name + '.wav'), 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((y * 32767).astype('<i2').tobytes())
D = 38  # the D two octaves below middle
# ---- achievements: it charges, it lands, it rings out. Better ones charge longer and land on a bigger chord.
for i, (up, n, chord, run) in enumerate(((.30, 2.2, (D, D + 12, D + 19), 4), (.38, 2.7, (D, D + 12, D + 15, D + 19), 5), (.50, 3.2, (D - 12, D, D + 12, D + 19, D + 22), 7), (.66, 4.0, (D - 12, D, D + 12, D + 19, D + 24, D + 28), 9))):
    y = np.zeros(int(SR * n)); put(y, rise(up, D + 36), 0, .62 + .06 * i); put(y, boom(.9 + .25 * i), up, 1.15); put(y, brass(chord, n - up, .8 + .12 * i), up, .95)
    put(y, steel(hz(D + 48), 1.6, 3.4), up, .26); put(y, shimmer(D + 36, n - up, run), up + .06, .42 + .05 * i)
    if i > 1: put(y, brass([c + (5 if i == 2 else 7) for c in chord[1:]], n - up - .42, 1), up + .42, .72); put(y, boom(1.2), up + .42, .7)  # and it lands again, higher
    save('Feat%d' % i, room(y, .26 + .04 * i))
# ---- streaks: no wait, since the kill has just happened. A steel crack and a stab that climbs with the streak.
for i in range(5):
    n = 1.0 + .28 * i; root = D + (0, 3, 5, 7, 12)[i]; y = np.zeros(int(SR * n)); put(y, boom(.55 + .2 * i, n), 0, .8 + .1 * i); put(y, steel(hz(root + 36), n, 6 - .6 * i), 0, .42)
    put(y, brass((root, root + 12, root + 19)[:2 + (i > 0)] + ((root + 24,) if i > 2 else ()), n, .75 + .12 * i), .012, .62 + .08 * i)
    if i > 0: put(y, shimmer(root + 24, n, 1 + 2 * i), .05, .30 + .05 * i)
    if i > 2: q = rise(.24, root + 36)[::-1]; put(y, q, .02, .35)
    save('Streak%d' % (i + 1), room(y, .16 + .05 * i, 1.1))
# ---- the tablet: a hand into a pocket, and the wreck of it coming down
x = T(.5); cloth = noise(len(x), 31, 500, 5200) * (np.exp(-((x - .10) / .055) ** 2) + .8 * np.exp(-((x - .29) / .07) ** 2)) * (.6 + .4 * noise(len(x), 32, 14, 60)); save('Pocket', cloth, .55)
x = T(.8); y = np.zeros(len(x))
for at, g, f in ((0, 1, 310), (.13, .55, 420), (.22, .3, 520), (.29, .16, 610)): put(y, steel(f, .3, 26) * .7 + noise(int(SR * .3), int(f), 200, 5200) * np.exp(-T(.3) * 60), at, g)
rng = np.random.default_rng(4)
for k in range(16): put(y, steel(rng.uniform(2600, 6800), .12, 45), .02 + .5 * rng.random() ** 1.5, rng.uniform(.05, .2))
save('Wreck', y, .85)
# ---- a sheet door swinging on dry hinges
x = T(.9); f = 520 + 160 * np.sin(2 * np.pi * 1.7 * x) + 60 * noise(len(x), 41, 3, 18); y = low(np.sign(sweep(f)) * (noise(len(x), 42, 20, 90) > .05), 2600) * np.exp(-((x - .3) / .24) ** 2)
save('Hinge', y, .4)
